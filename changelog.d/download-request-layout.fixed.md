**A media defined download of more than one file did not work with other equipment.** The list of
files the loader sends (`.LNR`) had its user defined data after every file name instead of once
after the last, so a target that follows ARINC 615A-3 Table 6.4.6-1 refused it. In the library,
`user_defined_data` moves from `FileRequest` to `DownloadRequest`.
