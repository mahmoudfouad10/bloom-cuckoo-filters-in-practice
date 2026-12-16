import io
import os
import urllib.request
import zipfile

commit = "7c5bf187d5096ccbcec6a16e02975d0af3328b01"
folder = "fastfilter_cpp/fastfilter_cpp"


def patch(path, old, new):
    with open(path, "rb") as f:
        text = f.read()
    if old.encode() in text:
        with open(path, "wb") as f:
            f.write(text.replace(old.encode(), new.encode()))
        print("patched", path)
    elif new.encode() not in text:
        raise SystemExit("patch failed: " + path)


if not os.path.exists(folder + "/src"):
    url = "https://codeload.github.com/FastFilter/fastfilter_cpp/zip/" + commit
    print("downloading", url)
    data = urllib.request.urlopen(url).read()
    with zipfile.ZipFile(io.BytesIO(data)) as z:
        z.extractall("fastfilter_cpp")
    os.rename("fastfilter_cpp/fastfilter_cpp-" + commit, folder)

# 1L and long are 32 bits on Windows
bloom = folder + "/src/bloom/bloom.h"
patch(bloom, "return 1L << (index & 63)", "return 1ULL << (index & 63)")
patch(bloom, "(1L << (bit & 63))", "(1ULL << (bit & 63))")
patch(folder + "/src/xorfilter/xorfilter.h",
      "long hash = t2vals[i].t2;", "uint64_t hash = t2vals[i].t2;")
print("FastFilter ready")
