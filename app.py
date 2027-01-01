import subprocess, os
from sentence_transformers import SentenceTransformer

model = SentenceTransformer("all-MiniLM-L6-v2")
exe = os.path.abspath("vectorforge.exe")        # tumhara C++ engine

docs = [line.strip() for line in open("docs.txt", encoding="utf-8") if line.strip()]

def to_text(vec):                               # numbers ko "0.1,0.2,..." banao
    return ",".join(str(float(x)) for x in vec)

# har document ko vector banakar CSV me likho: ID, values
vectors = model.encode(docs, normalize_embeddings=True)
with open("docs.csv", "w") as f:
    for i, v in enumerate(vectors):
        f.write(f"{i},{to_text(v)}\n")

subprocess.run([exe, "build", "docs.csv", "docs.bin"], check=True)

while True:
    query = input("\nSearch (band karne ke liye Enter): ")
    if not query:
        break
    q = model.encode(query, normalize_embeddings=True)
    out = subprocess.run([exe, "search", "docs.bin", to_text(q), "3"],
                         capture_output=True, text=True, check=True).stdout
    for line in out.splitlines():
        parts = line.split()                    # ["ID", "0", "distance", "0.9"]
        print(f"{docs[int(parts[1])]}   (distance {float(parts[3]):.3f})")