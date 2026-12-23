"""Cross-check the unsized startup and SN runtime ranges in three pinned ELFs."""

from collections import Counter, defaultdict
import struct
import unittest

from test_executable_boundaries import auxiliary, executable, unique_labels
from dependencies import branch


# Address movement relative to MOH3RDVD, in MOH3RDC and STUBRDVD.
DATA_DELTAS = {
    "__SN_Libsn_version_58": (-0x7800, 0x2609b0),
    "g_nRWasyncPhase": (-0x7800, 0x2609c0),
    "g_hHandle": (-0xa1e0, 0x2c9e80),
}


class SNRuntimeLayout(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.images = [auxiliary(name) for name in ("MOH3RDVD.ELF", "MOH3RDC.ELF", "STUBRDVD.ELF")]
        cls.labels = [unique_labels(image) for image in cls.images]
        cls.names = []
        for labels in cls.labels:
            names = defaultdict(set)
            for name, symbol in labels.items():
                if symbol:
                    names[symbol["address"]].add(name)
            cls.names.append(names)

    def addresses(self, name):
        return [labels[name]["address"] for labels in self.labels]

    def common_name(self, addresses):
        # A target can have several aliases, e.g. OSDisableInterrupts.
        return set.intersection(*(names[a] for names, a in zip(self.names, addresses)))

    def test_libsn_version_and_data_offsets(self):
        for name, deltas in DATA_DELTAS.items():
            dvd, dc, stub = self.addresses(name)
            self.assertEqual((dc - dvd, stub - dvd), deltas)
        for image, labels in zip(self.images, self.labels):
            marker = labels["__SN_Libsn_version"]
            self.assertEqual(marker["address"], labels["__SN_Libsn_version_58"]["address"] + 4)
            section = image.sections[marker["section"]]
            self.assertEqual(section["name"], ".data")
            offset = marker["address"] - section["address"]
            self.assertEqual(struct.unpack_from(">I", image.contents(section), offset)[0], 58)

    def classify_pair(self, high, low, starts, size):
        # lis followed immediately by ori (unsigned low half) or addi (signed).
        self.assertEqual(high[0] >> 26, 15)
        self.assertEqual((high[0] >> 16) & 31, 0)
        op = low[0] >> 26
        self.assertIn(op, (24, 14))
        source = (low[0] >> (21 if op == 24 else 16)) & 31
        self.assertEqual((high[0] >> 21) & 31, source)
        addresses = []
        for h, l in zip(high, low):
            self.assertEqual((h >> 16, l >> 16), (high[0] >> 16, low[0] >> 16))
            addend = l & 0xffff
            if op == 14 and addend >= 0x8000:
                addend -= 0x10000
            addresses.append(((h & 0xffff) << 16) + addend)
        if op == 14:
            self.assertNotEqual(source, 0)
            for image, address in zip(self.images, addresses):
                [section] = [s for s in image.sections if s["name"] == ".rodata"]
                offset = address - section["address"]
                self.assertGreaterEqual(offset, 0)
                self.assertEqual(struct.unpack_from(">d", image.contents(section), offset)[0], 2**31)
            return "double"
        if self.common_name(addresses):
            return "named"
        offsets = {a - start for a, start in zip(addresses, starts)}
        if len(offsets) == 1 and 0 <= addresses[0] - starts[0] < size:
            return "internal"
        # Anonymous data moves in several groups. The anchors measure layout
        # differences only and imply no ownership by the named objects.
        dvd, dc, stub = addresses
        for anchor, deltas in DATA_DELTAS.items():
            if (dc - dvd, stub - dvd) == deltas:
                for image, labels, addr in zip(self.images, self.labels, addresses):
                    section = image.sections[labels[anchor]["section"]]
                    self.assertTrue(section["address"] <= addr < section["address"] + section["size"])
                return anchor
        self.fail(f"Unexplained address pair at DVD target {dvd:#x}")

    def check_window(self, starts, size, label_count, expected):
        inventories = []
        blocks = []
        for image, start in zip(self.images, starts):
            labels = [s for s in image.symbols() if s["section"] and s["name"]
                      and start <= s["address"] < start + size]
            self.assertEqual(len(labels), label_count)
            self.assertTrue(all(s["size"] == s["type"] == 0 for s in labels))
            inventories.append({(s["name"], s["binding"], s["address"] - start) for s in labels})
            blocks.append(struct.unpack(f">{size // 4}I", executable(image, start, size)))
        self.assertEqual(inventories[0], inventories[1])
        self.assertEqual(inventories[0], inventories[2])

        words = list(zip(*blocks))
        counts = Counter()
        i = 0
        while i < len(words):
            group = words[i]
            if len(set(group)) == 1:
                counts["identical"] += 1
            elif group[0] >> 26 == 18:
                # Only the PC-relative displacement may change.
                self.assertEqual({w & 0xfc000003 for w in group}, {0x48000000 | (group[0] & 1)})
                targets = [branch(w, start + 4 * i)["target"] for w, start in zip(group, starts)]
                self.assertTrue(self.common_name(targets), hex(starts[0] + 4 * i))
                counts["branch"] += 1
            else:
                i += 1
                self.assertLess(i, len(words))
                self.assertGreater(len(set(words[i])), 1)
                counts[self.classify_pair(group, words[i], starts, size)] += 1
            i += 1
        self.assertEqual(counts, expected)

    def test_startup_operands(self):
        starts = self.addresses("__start")
        self.assertEqual(starts, [image.entry for image in self.images])
        self.assertEqual(self.addresses("__init_hardware"), [a + 872 for a in starts])
        self.check_window(starts, 872, 3, dict(identical=181, branch=11, named=8,
                                              internal=3, __SN_Libsn_version_58=2))

    def test_runtime_operands(self):
        # Align by the next sized function. Only the last four bytes of
        # the stub's eight leading zero bytes belong to this comparison.
        starts = [a - 12096 for a in self.addresses("PCwriteAsyncInit")]
        self.assertEqual(starts, [0x801ad06c, 0x801a7d4c, 0x8050279c])
        self.check_window(starts, 12096, 66, dict(identical=2784, branch=42, named=39,
                                                  internal=7, __SN_Libsn_version_58=16,
                                                  g_nRWasyncPhase=15, g_hHandle=21, double=1))

    def test_dvd_transfer_entries(self):
        reference = None
        for image, labels in zip(self.images, self.labels):
            start = labels["SNDVDRead_init"]["address"]
            end = labels["__cvt_fp2unsigned"]["address"]
            self.assertEqual(end - start, 776)
            block = executable(image, start, end - start)
            if reference is None:
                reference = block
            self.assertEqual(block, reference)
            entries = {s["address"]: name for name, s in labels.items()
                       if s and start <= s["address"] < end}
            self.assertEqual(len(entries), 7)
            for address in [*entries, end]:
                self.assertEqual(struct.unpack(">I", executable(image, address - 4, 4))[0], 0x4e800020)

            incoming = Counter()
            for section in image.sections:
                if section["flags"] & 6 != 6:
                    continue
                for i, (word,) in enumerate(struct.iter_unpack(">I", image.contents(section))):
                    if word >> 26 not in (16, 18):
                        continue
                    pc = section["address"] + 4 * i
                    edge = branch(word, pc)
                    if start <= edge["target"] < end and not start <= pc < end:
                        self.assertTrue(edge["linked"])
                        self.assertIn(edge["target"], entries)
                        incoming[entries[edge["target"]]] += 1
            self.assertEqual(incoming, dict(SNDVDRead_init=2, SNDVDReadAsync_next=2,
                                            SNDVDReadSync_next=5, SNDVDWrite_init=1,
                                            SNDVDWriteNoDMA_next=1))
