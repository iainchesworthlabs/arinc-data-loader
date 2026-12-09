**A download could finish without a file.** When a file from the target reached the loader before
the target's acknowledgement of the loader's file list, the loader refused the file, and if the
acknowledgement was lost the download ended without it. The loader now takes the file, in a
download and in an upload.
