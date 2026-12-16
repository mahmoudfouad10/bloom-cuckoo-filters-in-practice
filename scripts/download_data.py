import os
import sys
import urllib.request
import zipfile

# Tranco list: rank,domain. Pass a list ID to get a fixed version, e.g. python scripts/download_data.py 6W2N
# Without an ID the latest list is downloaded, so write down the date.
out = "data/top-1m.csv"

if os.path.exists(out):
    print(out, "already exists, nothing to do")
    sys.exit(0)

os.makedirs("data", exist_ok=True)

if len(sys.argv) > 1:
    url = "https://tranco-list.eu/download/" + sys.argv[1] + "/1000000"
    print("downloading", url)
    urllib.request.urlretrieve(url, out)
else:
    url = "https://tranco-list.eu/top-1m.csv.zip"
    print("downloading", url)
    urllib.request.urlretrieve(url, "data/top-1m.csv.zip")
    with zipfile.ZipFile("data/top-1m.csv.zip") as z:
        z.extract("top-1m.csv", "data")
    os.remove("data/top-1m.csv.zip")

with open(out) as f:
    lines = sum(1 for _ in f)
print("done:", lines, "lines")
