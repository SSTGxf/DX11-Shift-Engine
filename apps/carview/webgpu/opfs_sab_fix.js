// Safe OPFS FileSystemSyncAccessHandle read/write overrides for Emscripten WasmFS + PTHREADS.
// Some browsers (including Chromium with resizable SharedArrayBuffer or Safari) throw TypeError
// when passing a SharedArrayBuffer-backed view directly to FileSystemSyncAccessHandle.read/write.
// Fall back transparently to a reusable non-shared scratch Uint8Array so writes never fail with EINVAL.
addToLibrary({
  $shiftOpfsScratch: 'null',
  $shiftOpfsGetScratch__deps: ['$shiftOpfsScratch'],
  $shiftOpfsGetScratch: function(len) {
    if (!shiftOpfsScratch || shiftOpfsScratch.byteLength < len) {
      const cap = Math.min(Math.max(len, 262144), 16 * 1024 * 1024);
      shiftOpfsScratch = new Uint8Array(cap);
    }
    return shiftOpfsScratch;
  },

  _wasmfs_opfs_read_access__i53abi: true,
  _wasmfs_opfs_read_access__deps: ['$wasmfsOPFSAccessHandles', '$shiftOpfsGetScratch'],
  _wasmfs_opfs_read_access: (accessID, bufPtr, len, pos) => {
    const accessHandle = wasmfsOPFSAccessHandles.get(accessID);
    const data = HEAPU8.subarray(bufPtr, bufPtr + len);
    try {
      return accessHandle.read(data, { at: pos });
    } catch (e) {
      if (e && e.name === 'TypeError') {
        try {
          let total = 0;
          while (total < len) {
            const step = Math.min(len - total, 16 * 1024 * 1024);
            const scratch = shiftOpfsGetScratch(step).subarray(0, step);
            const n = accessHandle.read(scratch, { at: pos + total });
            if (n > 0) HEAPU8.set(scratch.subarray(0, n), bufPtr + total);
            total += n;
            if (n < step) break;
          }
          return total;
        } catch (e2) {
          return -29; // -EIO
        }
      }
      return -29; // -EIO
    }
  },

  _wasmfs_opfs_write_access__i53abi: true,
  _wasmfs_opfs_write_access__deps: ['$wasmfsOPFSAccessHandles', '$shiftOpfsGetScratch'],
  _wasmfs_opfs_write_access: (accessID, bufPtr, len, pos) => {
    const accessHandle = wasmfsOPFSAccessHandles.get(accessID);
    const data = HEAPU8.subarray(bufPtr, bufPtr + len);
    try {
      return accessHandle.write(data, { at: pos });
    } catch (e) {
      if (e && e.name === 'TypeError') {
        try {
          let total = 0;
          while (total < len) {
            const step = Math.min(len - total, 16 * 1024 * 1024);
            const scratch = shiftOpfsGetScratch(step).subarray(0, step);
            scratch.set(HEAPU8.subarray(bufPtr + total, bufPtr + total + step));
            const n = accessHandle.write(scratch, { at: pos + total });
            total += n;
            if (n < step) break;
          }
          return total;
        } catch (e2) {
          return -29; // -EIO
        }
      }
      return -29; // -EIO
    }
  },
});
