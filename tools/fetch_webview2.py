"""Fetch the pinned launcher loader; retain its license and verify the package hash."""
import hashlib
from pathlib import Path
import urllib.request
import zipfile

root = Path(__file__).resolve().parents[1]
version = '1.0.2903.40'
expected = 'ef128016dd1e51c59178c827ed5b8aa3322c57afa8675d930f8109505542ad74'
package = root / 'build/deps/webview2.nupkg'
package.parent.mkdir(parents=True, exist_ok=True)
url = f'https://api.nuget.org/v3-flatcontainer/microsoft.web.webview2/{version}/microsoft.web.webview2.{version}.nupkg'
data = urllib.request.urlopen(url, timeout=60).read()
if hashlib.sha256(data).hexdigest() != expected:
    raise SystemExit('WebView2 package hash mismatch; no loader written.')
package.write_bytes(data)
dest = root / 'launcher/third_party/webview2/x64/WebView2Loader.dll'
dest.parent.mkdir(parents=True, exist_ok=True)
with zipfile.ZipFile(package) as archive:
    dest.write_bytes(archive.read('build/native/x64/WebView2Loader.dll'))
print('Verified and extracted WebView2', version)
