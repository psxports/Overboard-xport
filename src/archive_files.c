#include "native_heap.h"
#include "game_clock.h"
#include "memory_frontier.h"
#include "loading.h"
#include "archive_files.h"
#include "draft_signatures.h"
#include "native_cd_toc.h"
#include "native_runtime.h"
#include <string.h>

typedef struct
{
    uint32 open, position, frame, size;
} ARCHIVE_FILE;

typedef struct
{
    char path[20];
    uint32 frame, size;
} FILE_LOCATION;

static ARCHIVE_FILE files[3];
static FILE_LOCATION locations[10];
static uint32 next_location;
static uint32 sector_reads, fills;
static uint32 block_sectors = 128;
static uint32 block_valid, block_number, block_age, cache_allocated;

uint32 archive_reset(void)
{
    FUNCTION_MARKER(0x80054CFCu, "SLES_008.65");
    for (uint32 i = 0; i < 3; ++i)
    {
        files[i].open = 0;
    }
    next_location = 0;
    for (uint32 i = 0; i < 10; ++i)
    {
        locations[i].path[0] = 0;
    }
    fills = sector_reads = 0;
    return 0;
}

static uint32 archive_frame(CdlLOC position)
{
    FUNCTION_MARKER(0x80054D50u, "SLES_008.65");
    uint32 minute = 10u * (position.minute >> 4) + (position.minute & 15);
    uint32 second = 10u * (position.second >> 4) + (position.second & 15);
    uint32 frame = 10u * (position.sector >> 4) + (position.sector & 15);
    return 4500u * minute + 75u * second + frame;
}

static uint32 archive_open(char *name)
{
    FUNCTION_MARKER(0x80054EFCu, "SLES_008.65");
    if (*name == '_')
        ++name;
    for (size_t i = 0;; ++i)
    {
        size_t length = strlen(name);
        ob_native_pump();
        if (i >= length)
            break;
        if (name[i] >= 'a' && name[i] <= 'z')
            name[i] -= 32;
    }
    uint32 index = 0;
    while (index < 3 && files[index].open)
    {
        ++index;
    }
    if (index == 3)
        return UINT32_MAX;

    FILE_LOCATION location = {0};
    uint32 length = 0;
    if (*name != '\\')
        location.path[length++] = '\\';
    for (char ch = *name; ch; ch = *++name)
    {
        if (length >= sizeof(location.path) - 3)
            return UINT32_MAX;
        location.path[length++] = (char)ch;
    }
    ob_native_pump();
    memcpy(location.path + length, ";1", 3);
    ob_native_pump();

    uint32 match = 0;
    for (; match < 10; ++match)
    {
        sint32 equal = strcmp(locations[match].path, location.path) == 0;
        ob_native_pump();
        if (equal)
            break;
    }
    if (match < 10)
    {
        location.frame = locations[match].frame;
        location.size = locations[match].size;
    }
    else
    {
        CdlFILE entry;
        uint32 attempts = 0;
        for (;;)
        {
            CdlFILE *found = CdSearchFile(&entry, location.path);
            ob_native_pump();
            if (found)
                break;
            if (++attempts == 1000)
                return UINT32_MAX;
        }
        location.frame = archive_frame(entry.pos);
        location.size = entry.size;
    }
    files[index].open = 1;
    files[index].position = 0;
    files[index].frame = location.frame;
    files[index].size = location.size;
    memcpy(locations[next_location].path, location.path, sizeof(location.path));
    ob_native_pump();
    locations[next_location].frame = location.frame;
    locations[next_location].size = location.size;
    next_location = (next_location + 1) % 10;
    return index;
}

uint32 archive_close(uint32 index)
{
    FUNCTION_MARKER(0x800551B0u, "SLES_008.65");
    if (index >= 3)
        return UINT32_MAX;
    files[index].open = 0;
    return 0;
}

uint32 archive_seek(uint32 index, uint32 offset, uint32 origin)
{
    FUNCTION_MARKER(0x800551F8u, "SLES_008.65");
    if (index >= 3 || !files[index].open)
        return UINT32_MAX;
    ARCHIVE_FILE *file = &files[index];
    if (origin == 0)
        file->position = offset;
    else if (origin == 1)
        file->position += offset;
    else if (origin == 2)
        file->position = file->size + offset;
    return file->position;
}

uint32 archive_size(uint32 index)
{
    FUNCTION_MARKER(0x800556D8u, "SLES_008.65");
    XASSERT(index < 3);
    return index < 3 ? files[index].size : 0;
}

uint32 archive_read_sectors(uint32 frame, uint32 destination, uint32 sectors)
{
    FUNCTION_MARKER(0x800552D4u, "SLES_008.65");
    CdlLOC position = {0};
    sint32 cd_sync_event, cd_error_event, result;
    ++sector_reads;
    cd_position((sint32)frame, &position);
    cd_sync_event = OpenEvent(0xF0000003u, 32, 0x2000, NULL);
    ob_native_pump();
    cd_error_event = OpenEvent(0xF0000003u, 0x8000, 0x2000, NULL);
    ob_native_pump();
    EnableEvent(cd_sync_event);
    ob_native_pump();
    EnableEvent(cd_error_event);
    ob_native_pump();
    cd_command(2, &position, 0);
    CloseEvent(cd_sync_event);
    ob_native_pump();
    CloseEvent(cd_error_event);
    ob_native_pump();
    ob_draft_unresolved_call(0x80058a98u, 3u, sectors, destination, 128);
    while (1)
    {
      result = ob_draft_unresolved_call(0x80058ba0u, 2u, 1, 0);
      if (((sint32)(result) <= (sint32)(0)))
        break;
      ob_draft_unresolved_call(0x80059ca8u, 1u, 0);
    }

    return result;
}

uint32 archive_read(uint32 destination, uint32 bytes, uint32 index)
{
    FUNCTION_MARKER(0x800553D0u, "SLES_008.65");
    XASSERT(index < 3);
    if (index >= 3)
        return 0;
    ARCHIVE_FILE *file = &files[index];
    uint32 position = file->position;
    if (file->size < bytes + position)
        bytes = file->size - position;
    if (!bytes)
        return 0;
    if (!block_sectors)
        xport_mips_break(7u);
    uint32 frame = file->frame;
    uint32 first = ((position >> 11) + frame) / block_sectors;
    uint32 last = (((position + bytes - 1) >> 11) + frame) / block_sectors;
    uint32 offset = position + (frame << 11) - ((first * block_sectors) << 11);
    uint32 remaining = bytes;
    sint32 count = (sint32)(last - first + 1);
    for (sint32 i = 0; i < count; ++i)
    {
        uint32 block = first + (uint32)i;
        if (!block_valid || block_number != block)
        {
            archive_read_sectors(block * block_sectors, r_u32(0x800882B4u), block_sectors);
            block_number = block;
            block_valid = 1;
            block_age = fills++;
        }
        uint32 capacity = block_sectors << 11;
        uint32 chunk = capacity < remaining + offset ? capacity - offset : remaining;
        ob_draft_unresolved_call(0x80063FC8u, 3u, destination, r_u32(0x800882B4u) + offset, chunk);
        remaining -= chunk;
        if (!remaining)
            break;
        destination += chunk;
        offset = 0;
    }
    file->position += bytes;
    return bytes;
}

uint32 archive_cache_release(void)
{
    FUNCTION_MARKER(0x80055808u, "SLES_008.65");
    block_valid = 0;
    uint32 result = sub_80026758(0x800882B4u);
    cache_allocated = 0;
    return result;
}

uint32 archive_cache_allocate(uint32 kib)
{
    FUNCTION_MARKER(0x8005577Cu, "SLES_008.65");
    block_sectors = (uint16)kib >> 1;
    block_valid = 0;
    w_u32(0x800882B4u, 0);
    sub_80026694(0x800882B4u, block_sectors << 11, 0);
    cache_allocated = 1;
    return 1;
}

uint32 archive_cache_default(void)
{
    FUNCTION_MARKER(0x800556F4u, "SLES_008.65");
    return archive_cache_allocate(256);
}

static sint32 archive_count;
static uint32 archive_indices[31];
uint32 resource_pin_depth;

uint32 read_resource_block(uint32 handle)
{
    FUNCTION_MARKER(0x80025ABCu, "SLES_008.65");
    uint32 key = r_u32(handle);
    uint32 offset = (key & ~63u) >> 4;
    uint32 selector = (key >> 2) & 15;
    /* selector zero originally reads the adjacent frame timestamp */
    uint32 file = selector ? archive_indices[selector - 1] : fps_previous_ms;
    uint32 header = ob_draft_scratch_acquire(152);
    uint32 offsets = header + 24;
    uint32 error = 300;
    if (archive_seek(file, offset, 0) != offset)
        goto done;
    error = 301;
    if (archive_read(header, 20, file) != 20)
        goto done;
    error = 302;
    if (r_u32(header) != key)
        goto done;

    uint32 size = r_u32(header + 4);
    sub_80026694(handle, size, 7);
    error = 303;
    if (archive_read(r_u32(handle), size, file) != size)
        goto done;
    if (load_progress_callback)
    {
        load_progress_callback(size);
        ob_native_pump();
    }

    uint32 remaining = r_u32(header + 16);
    uint32 payload = r_u32(handle);
    while (remaining)
    {
        uint32 count = remaining > 32 ? 32 : remaining;
        remaining -= count;
        error = 304;
        if (archive_read(offsets, count * 4, file) != count * 4)
            goto done;
        for (uint32 i = 0; i < count; ++i)
        {
            uint32 field = r_u32(offsets + 4 * i);
            error = 305;
            if (field > size - 4)
                goto done;
            uint32 slot = ob_memory_slot_address(r_u16(payload + field));
            w_u32(payload + field, slot);
            error = 306;
            if (!slot)
                goto done;
        }
    }
    sub_80026898(handle, r_u16(header + 14));
    if (resource_pin_depth && !(r_u32(handle) & 3))
    {
        uint32 refs = r_u32(handle) - 6;
        w_u16(refs, r_u16(refs) + 1);
    }
    error = 0;
done:
    ob_draft_scratch_release(header);
    return error;
}

static sint32 read_archive_file(uint32 handle, char *path)
{
    FUNCTION_MARKER(0x80025CB4u, "SLES_008.65");
    uint32 file = archive_open(path);
    if (file == UINT32_MAX)
        return 0;
    uint32 length = archive_size(file);
    sub_80026694(handle, length, 1u);
    uint32 received = archive_read(r_u32(handle), length, file);
    archive_close(file);
    return received == length ? (sint32)received : 0;
}

static uint32 directory_signature_matches(uint32 data, const char *signature)
{
    FUNCTION_MARKER(0x80025D6Cu, "SLES_008.65");
    for (uint32 i = 0; i < 8; ++i)
    {
        if (r_u8(data + i) != (uint8)signature[i])
            return 0;
    }
    return UINT32_MAX;
}

sint32 open_resource_directory(void)
{
    FUNCTION_MARKER(0x80024F24u, "SLES_008.65");
    char path[] = "RES.RDR";
    uint32 handle = ob_draft_scratch_acquire(4);
    sint32 error = 100;
    sint32 length = read_archive_file(handle, path);
    if (length < 12)
        goto done;
    uint32 directory = r_u32(handle);
    uint32 valid = directory_signature_matches(directory, "RDR2   ");
    ob_native_pump();
    if (!valid)
        goto done;
    archive_count = (sint32)r_u32(directory + 8);
    error = 101;
    if (archive_count >= 32 || archive_count > (length - 12) / 64)
        goto done;
    for (sint32 i = 0; i < archive_count; ++i)
    {
        char name[65];
        uint32 record = directory + 12 + 64 * (uint32)i;
        for (uint32 j = 0; j < 64; ++j)
        {
            name[j] = (char)r_u8(record + j);
        }
        name[64] = 0;
        uint32 file = archive_open(name);
        archive_indices[i] = file;
        error = 102;
        if ((sint32)file < 0)
            goto done;
    }
    sub_80026758(handle);
    memcpy(path, "RES.RDA", sizeof(path));
    error = 200;
    length = read_archive_file(handle, path);
    if (length < 16)
        goto done;
    directory = r_u32(handle);
    valid = directory_signature_matches(directory, "RDA2   ");
    ob_native_pump();
    if (!valid)
        goto done;
    resource_directory_count = (uint16)r_u32(directory + 8);
    if (resource_directory_count > (length - 16) / 4)
        goto done;
    for (uint32 id = 1; id < resource_directory_count; ++id)
    {
        error = 201;
        if (!sub_80027CD0(id))
            goto done;
        uint32 entry = directory + 16 + 4 * id;
        if (r_u32(entry) == 257)
            create_resource_type(id);
        else
        {
            uint32 slot = ob_draft_unresolved_call(0x80027DF8u, 1u, id);
            w_u32(slot, r_u32(entry));
        }
    }
    sub_80026758(handle);
    ob_native_pump();
    register_resource_load(RESOURCE_LIST, load_resource_list);
    ob_native_pump();
    error = 0;
done:
    ob_draft_scratch_release(handle);
    return error;
}

uint32 install_resource_directory(uint16 identifier)
{
    FUNCTION_MARKER(0x800251E8u, "SLES_008.65");
    uint32 handle = ob_memory_slot_address(identifier);
    sub_800256CC(handle);
    ob_memory_lock_handle(handle, 1);
    uint32 data = r_u32(handle);
    uint32 bytes = r_u32(data + 12);
    for (sint32 i = 1; i < r_s32(data + 8); ++i)
    {
        uint32 key = r_u32(data + 16 + 4 * (uint32)i);
        if (key == 1)
            continue;
        uint32 slot = ob_memory_slot_address((uint16)i);
        if (!(r_u32(slot) & 3))
            sub_80026758(slot);
        w_u32(slot, key);
    }
    ob_memory_unlock_handle(handle, 1);
    sub_80026758(handle);
    return bytes;
}
