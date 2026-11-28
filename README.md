# Rain Defender · The Broken Seasons

The desktop and mobile clients each run four story chapters and Endless locally. They share artwork, a points leaderboard and global chat. Outfits, currency and chapter records are saved on each device.

| Directory | Runtime | Purpose |
| --- | --- | --- |
| `pc_client/` | C++17, Qt 6 Widgets, Multimedia, Network and WebSockets | Native desktop game |
| `mobile_client/` | Vite, vanilla JavaScript and HTML5 Canvas | Landscape touch game and PWA |
| `server/` | FastAPI, SQLite and WebSockets | Scores, chat, presence, shared sprites and the built mobile site |

### Build the mobile client

From the repository root, with Node.js 22.12+ and npm installed:

```sh
cd mobile_client
npm install
npm run build
cd ..
```

The build copies the required sprites and manifest into `dist/`. For a development server with hot reload, run `npm run dev -- --host 0.0.0.0` inside `mobile_client/` and set the backend URL in Settings.

### Start the shared server

From the repository root:

```sh
cd server
python3 -m venv .venv
.venv/bin/python -m pip install -r requirements.txt
.venv/bin/uvicorn main:app --host 0.0.0.0 --port 8000
```

Open `http://localhost:8000/`. Build mobile before starting FastAPI so it mounts the site. Scores and chat persist in `server/rain_defender.db`.

### Run the PC client on macOS

With Homebrew Qt 6 and CMake installed, run from the repository root:

```sh
cmake -S pc_client -B pc_client/build -DCMAKE_PREFIX_PATH="$(brew --prefix qt)"
cmake --build pc_client/build --parallel
open pc_client/build/RainDefender.app
```

For a Qt Online Installer SDK, substitute its macOS Qt prefix and install the matching Multimedia and WebSockets components. Community defaults to `http://localhost:8000`.

### Connect a phone

Join the phone and computer to the same Wi-Fi or hotspot. Open the LAN URL printed by FastAPI on the phone, allow incoming connections on port 8000 if prompted, and rotate to landscape. When using a phone hotspot, use the computer’s address on that hotspot. The hosted game uses the same origin for sprites, scores and chat. For installable offline PWA caching on a phone, serve the build over HTTPS.
# RainDefender
