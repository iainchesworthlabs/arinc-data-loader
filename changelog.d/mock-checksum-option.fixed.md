**The mock target asked for a file with the wrong check value.** In the `checksum` option of an
upload it sent the check value of the load header's entry, which can be of any type, in place of
the 16-bit CRC. Another loader could refuse the request.
