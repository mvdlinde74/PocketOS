#pragma once

#include <stdint.h>

class File
{
public:
    enum class Result : uint8_t
    {
        Ok = 0,
        NotFound,
        AlreadyExists,
        NoSpace,
        BufferTooSmall,
        InvalidArgument,
        AccessDenied,
        NotSupported,
        IoError
    };

    enum class Mode : uint8_t
    {
        Read = 0,       // Existing file, read only.
        ReadWrite,      // Existing file, no truncation.
        CreateNew,      // Create empty file; fail if it exists.
        Truncate        // Create or truncate; read/write.
    };

    virtual ~File() = default;

    // Counts are bytes. Successful short reads are permitted; zero bytes
    // with Ok and nonzero capacity means EOF. A zero-byte request is a no-op.
    // transferred is always set, including on failure. Cursor advances by
    // transferred. Writes may be partial; never silently discard bytes.
    virtual Result read(void* data, uint32_t capacity,
                        uint32_t& transferred) = 0;
    virtual Result write(const void* data, uint32_t size,
                         uint32_t& transferred) = 0;

    // Absolute byte offset, from zero through EOF inclusive.
    // Seeking beyond EOF fails and leaves the cursor unchanged.
    virtual Result seek(uint32_t offset) = 0;
    virtual Result tell(uint32_t& offset) const = 0;
    virtual Result size(uint32_t& bytes) const = 0;

    // Flush pending writes; durability depends on the backing device.
    virtual Result flush() = 0;
    // Flush then close. On failure the file remains open for retry.
    // Repeated close after success is Ok. Other operations on a closed
    // file return InvalidArgument. Destruction releases the handle;
    // callers must explicitly close to observe flush errors.
    virtual Result close() = 0;
};
