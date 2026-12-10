**One lost acknowledgement could end an operation.** After receiving a file, the loader stayed
exactly as long as the target waits before sending the last block again, so the repeat could
arrive just after it had gone. It now stays half a second longer.
