import unittest
from tools.kg_probe import Framer, parse_frame, read_request


class ProbeTest(unittest.TestCase):
    frame = b":r50=2,215,2056,200,5408,4592,9437,14353,134,0,0,0,162,30682,"

    def test_manual_fixture(self):
        command, values = parse_frame(self.frame, 2)
        self.assertEqual(command, 50)
        self.assertEqual(values[0]/100, 20.56)
        self.assertEqual(values[6]-100, 34)

    def test_fragmentation_noise_and_overflow(self):
        f = Framer()
        self.assertEqual(f.feed(b"noise" + b":" + b"1"*300 + b"\r\n"), [])
        frames = []
        for byte in self.frame + b"\r\n" + self.frame + b"\r\n":
            frames.extend(f.feed(bytes([byte])))
        self.assertEqual(frames, [self.frame, self.frame])

    def test_checksum_address_and_truncation(self):
        for frame, address in [(self.frame, 1), (self.frame.replace(b",215,",b",0,"),2), (self.frame[:-1],2)]:
            with self.assertRaises(ValueError):
                parse_frame(frame,address)

    def test_only_read_requests(self):
        self.assertEqual(read_request(50,1),b":R50=1,2,1,\r\n")
        self.assertEqual(read_request(51,99),b":R51=99,2,1,\r\n")
        for command, address in [(20,1),(50,0),(50,100),(99,1)]:
            with self.assertRaises(ValueError): read_request(command,address)


if __name__ == "__main__": unittest.main()
