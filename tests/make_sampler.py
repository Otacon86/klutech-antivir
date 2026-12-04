"""Generate harmless KLUTECH ANTIVIR sampler signatures and text fixtures."""

from pathlib import Path


ROOT = Path(__file__).resolve().parents[1]
DATABASE = ROOT / "tests" / "signatures" / "sampler.ndb"
FIXTURES = ROOT / "tests" / "sampler"
TARGET_SIZE = 128 * 1024
FILLER_OFFSET = 1048576

HITS = {
    "hit-001.txt": b"KAV-SAMPLER-TEST-HIT-001",
    "hit-002.txt": b"KAV-SAMPLER-TEST-HIT-002",
    "hit-003.txt": b"KAV-SAMPLER-TEST-HIT-003",
    "hit-004.txt": b"KAV-SAMPLER-TEST-HIT-004",
}


def write_bytes(path, data):
    with path.open("wb") as output:
        output.write(data)


def main():
    FIXTURES.mkdir(parents=True, exist_ok=True)
    DATABASE.parent.mkdir(parents=True, exist_ok=True)

    records = []
    for index, filename in enumerate(sorted(HITS), 1):
        marker = HITS[filename]
        name = "KAV-SAMPLER-TEST-HIT-%03d" % index
        records.append("%s:0:*:%s" % (name, marker.hex().upper()))
        write_bytes(
            FIXTURES / filename,
            b"KLUTECH ANTIVIR harmless sampler fixture\r\n"
            b"Marker: " + marker + b"\r\n",
        )

    write_bytes(
        FIXTURES / "no-hit.txt",
        b"KLUTECH ANTIVIR harmless sampler negative fixture\r\n",
    )

    database_size = sum(len(record) + 2 for record in records)
    filler_index = 1
    while database_size < TARGET_SIZE:
        name = "KAV-SAMPLER-TEST-PADDING-%05d" % filler_index
        marker = ("KAVPAD%08X" % filler_index).encode("ascii")
        record = "%s:1:%d:%s" % (
            name,
            FILLER_OFFSET,
            marker.hex().upper(),
        )
        records.append(record)
        database_size += len(record) + 2
        filler_index += 1

    write_bytes(DATABASE, ("\r\n".join(records) + "\r\n").encode("ascii"))
    actual_size = DATABASE.stat().st_size
    print(
        "Created %s (%d bytes, %d entries; %d hit signatures, %d padding entries)"
        % (
            DATABASE.relative_to(ROOT),
            actual_size,
            len(records),
            len(HITS),
            filler_index - 1,
        )
    )
    print("Fixture files: %s" % FIXTURES.relative_to(ROOT))


if __name__ == "__main__":
    main()
