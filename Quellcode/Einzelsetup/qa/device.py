#!/usr/bin/env python3
"""Real esptool 4.8.1 CLI and commands, simulated USB transport and 4 MB flash."""
import hashlib
import os
from pathlib import Path
import sys
import zlib

import esptool
from esptool.targets.esp8266 import ESP8266StubLoader

assert esptool.__version__ == "4.8.1"
assert sys.argv[1:5] == ["--chip","esp8266","--port","COM17"]
path = Path(os.environ["SIMULATED_FLASH"])
storage = bytearray(path.read_bytes())
assert len(storage) == 4194304

class Device(ESP8266StubLoader):
    def __init__(self):
        # No serial object or physical port is created in this test.
        self.secure_download_mode = False

    def get_chip_description(self): return "ESP8266EX"
    def get_chip_features(self): return ["WiFi"]
    def get_crystal_freq(self): return 26
    def read_mac(self, kind): return (2, 0, 0, 0, 0, 0) if kind=="BASE_MAC" else None
    def run_stub(self): return self
    def change_baud(self, baud): assert baud in (115200, 460800)
    def flash_spi_attach(self, value): assert value == 0
    def flash_id(self): return 0x164020
    def flash_set_parameters(self, size): assert size == len(storage)
    def read_reg(self, *args, **kwargs): return 0
    def hard_reset(self): pass
    def soft_reset(self, stay): assert stay
    def flash_begin(self, size, offset): assert size == offset == 0
    def flash_defl_finish(self, reboot): assert not reboot

    def flash_defl_begin(self, n, compressed, offset):
        assert (offset == 0 and n <= 1024*1024) or (offset == 0x3f7000 and n == 16)
        end = offset + ((n+4095)//4096)*4096
        storage[offset:end] = b"\xff"*(end-offset)
        self.offset = offset
        self.decoder = zlib.decompressobj()
        return (compressed+self.FLASH_WRITE_SIZE-1)//self.FLASH_WRITE_SIZE

    def flash_defl_block(self, block, seq, timeout=None):
        data = self.decoder.decompress(block)
        storage[self.offset:self.offset+len(data)] = data
        self.offset += len(data)

    def flash_md5sum(self, addr, length):
        return hashlib.md5(storage[addr:addr+length]).hexdigest()

    def read_flash(self, addr, length, progress):
        expected = int(os.environ.get("SIMULATED_READ_SIZE", len(storage)))
        assert addr == 0 and length == expected and length in (0x100000, len(storage))
        if progress: progress(length,length)
        return storage[:length]

    def erase_region(self, addr, length):
        assert (addr, length) == (0x3f7000, 0x3000)
        storage[addr:addr+length] = b"\xff" * length
        # Report success but leave a stuck bit or damage the original code.
        # A real esptool verify_flash must catch either fault on the next run.
        fault = os.environ.get("SIMULATED_ERASE_FAULT", "")
        if fault == "settings":
            storage[addr+length-1] = 0xfe
        elif fault == "firmware":
            storage[0x2000] ^= 1
        else:
            assert not fault

esptool.main(argv=sys.argv[1:], esp=Device())
path.write_bytes(storage)
