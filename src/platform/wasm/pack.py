from pathlib import Path
import base64, hashlib
p=Path(__file__).resolve().parent
b=(p/'build/pocketos.wasm').read_bytes()
html=(p/'boot.html.in').read_text().replace('@PAYLOAD@',base64.b64encode(b).decode()).replace('@SHA256@',hashlib.sha256(b).hexdigest())
(p/'build/pocketos.html').write_text(html)
