from datasets import load_dataset
import os, json
 
print("Downloading C++ automotive code from HuggingFace...")
 
# bigcode/the-stack-smol — filtered to C++ only, small size
ds = load_dataset("bigcode/the-stack-smol", data_dir="data/c++", split="train", streaming=True)
 
os.makedirs("hf_cpp_src", exist_ok=True)
 
count = 0
for item in ds:
    if count >= 500:  # grab 500 C++ files
        break
    content = item.get("content", "")
    # Filter for automotive/embedded patterns
    keywords = ["socket","connect","send","receive","parse","header",
                "message","timeout","buffer","address","protocol",
                "serial","can","uds","doip","diag","ecu","autosar"]
    if any(kw in content.lower() for kw in keywords) and len(content) > 200:
        fname = f"hf_cpp_src/file_{count:04d}.cpp"
        with open(fname, "w", encoding="utf-8", errors="replace") as f:
            f.write(content)
        count += 1
        if count % 50 == 0:
            print(f"  Downloaded {count} files...")
 
print(f"Done — {count} files saved to hf_cpp_src/")