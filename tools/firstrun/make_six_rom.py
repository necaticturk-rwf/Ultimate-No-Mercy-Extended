"""Materialize the same six-man ROM that the game builds in memory from No Mercy USA Rev 1."""
import argparse
import hashlib
from pathlib import Path
import tempfile

from mkplan import REV1_SHA1, six_rom


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("stock", type=Path)
    parser.add_argument("output", type=Path)
    args = parser.parse_args()
    if args.stock.stat().st_size != 32 * 1024 * 1024:
        parser.error("expected the 32 MiB big-endian No Mercy USA Rev 1 ROM")
    stock = args.stock.read_bytes()
    if hashlib.sha1(stock).hexdigest() != REV1_SHA1:
        parser.error("the stock ROM fingerprint does not match No Mercy USA Rev 1")
    if args.output.exists():
        parser.error("the output already exists")

    patched = six_rom(stock)
    args.output.parent.mkdir(parents=True, exist_ok=True)
    with tempfile.NamedTemporaryFile(dir=args.output.parent, delete=False) as f:
        temporary = Path(f.name)
        try:
            f.write(patched)
            f.close()
            temporary.rename(args.output)
        finally:
            temporary.unlink(missing_ok=True)
    print("six-man runtime SHA-1:", hashlib.sha1(patched).hexdigest())


if __name__ == "__main__":
    main()
