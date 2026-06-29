from pathlib import Path
import gzip
import shutil
import time
import urllib.request
import zipfile


ROOT = Path(__file__).resolve().parents[1]
OUT_DIR = ROOT / "data" / "emnist"
ZIP_PATH = OUT_DIR / "emnist-gzip.zip"
URL = "https://biometrics.nist.gov/cs_links/EMNIST/gzip.zip"

FILES = [
    "emnist-digits-train-images-idx3-ubyte.gz",
    "emnist-digits-train-labels-idx1-ubyte.gz",
    "emnist-digits-test-images-idx3-ubyte.gz",
    "emnist-digits-test-labels-idx1-ubyte.gz",
]


def download_zip():
    OUT_DIR.mkdir(parents=True, exist_ok=True)
    if ZIP_PATH.exists():
        if zipfile.is_zipfile(ZIP_PATH):
            print(f"using existing zip: {ZIP_PATH}")
            return

    print(f"downloading EMNIST from: {URL}")
    print("this file is large; the first download may take several minutes")

    for attempt in range(1, 11):
        existing = ZIP_PATH.stat().st_size if ZIP_PATH.exists() else 0
        headers = {"User-Agent": "Mozilla/5.0"}
        if existing > 0:
            headers["Range"] = f"bytes={existing}-"
            print(f"resume attempt {attempt}: already have {existing} bytes")
        else:
            print(f"download attempt {attempt}")

        request = urllib.request.Request(URL, headers=headers)
        try:
            with urllib.request.urlopen(request, timeout=60) as src, ZIP_PATH.open("ab" if existing else "wb") as dst:
                while True:
                    chunk = src.read(1024 * 1024)
                    if not chunk:
                        break
                    dst.write(chunk)
        except Exception as exc:
            print(f"download interrupted: {exc}")
            time.sleep(2)
            continue

        if zipfile.is_zipfile(ZIP_PATH):
            print(f"downloaded: {ZIP_PATH}")
            return

        print("zip is still incomplete; continuing download")
        time.sleep(2)

    raise RuntimeError(f"failed to download a complete EMNIST zip: {ZIP_PATH}")


def extract_digits():
    with zipfile.ZipFile(ZIP_PATH, "r") as zf:
        names = set(zf.namelist())
        for name in FILES:
            zip_name = f"gzip/{name}"
            if zip_name not in names:
                raise RuntimeError(f"missing {zip_name} in {ZIP_PATH}")

            gz_path = OUT_DIR / name
            raw_path = OUT_DIR / name[:-3]

            if not gz_path.exists():
                print(f"extracting: {zip_name}")
                with zf.open(zip_name) as src, gz_path.open("wb") as dst:
                    shutil.copyfileobj(src, dst)

            if not raw_path.exists():
                print(f"decompressing: {gz_path.name}")
                with gzip.open(gz_path, "rb") as src, raw_path.open("wb") as dst:
                    shutil.copyfileobj(src, dst)

            print(f"ready: {raw_path}")


def main():
    download_zip()
    extract_digits()
    print(f"EMNIST Digits files are ready in: {OUT_DIR}")


if __name__ == "__main__":
    main()
