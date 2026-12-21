# libudfread integration

These files are from [VideoLAN libudfread](https://github.com/videolan/libudfread),
licensed under LGPL-2.1-or-later; see `COPYING` and the source headers.

The launcher uses the library's block-input interface to read UDF volumes directly
from a USB mass-storage optical drive. It does not use the host-file backend, write
to media, or implement Blu-ray video playback/decryption. This supports browsing and
copying ordinary files from UDF data discs, including UDF 2.50 metadata partitions.
