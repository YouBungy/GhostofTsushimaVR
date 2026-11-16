# GoTVR workspace

Read [docs/ARCHITECTURE_AND_RULES.md](docs/ARCHITECTURE_AND_RULES.md) before mod work.
It contains the file map, preserved behavior, owner rules, required playbook/AFW
references and unresolved issues. Read [docs/BUILDING.md](docs/BUILDING.md) to build.
Consult existing Claude research and the VR Modding Playbook for current and future
mod problems; fact-check their claims rather than treating hypotheses as proven.

Never push diagnostic photos, screenshots, logs, captures, binaries, handoff folders,
or personal paths, names or emails to main. Run tools/check_publish.sh before any push.
Push only when the owner explicitly asks.

Work on GPTHANDOFF unless instructed otherwise. Never force-push or rewrite published
history without specific approval. Keep research and handoff documents local-only;
consolidate durable knowledge in normal documentation. Retain required third-party
copyright and license notices. Public source must build without private handoff folders.

Do not launch the game or simulator or control the desktop without authorization.
Never delete captures, logs or INI backups. Back up before installation, install only
with the game closed, and preserve current settings and both foveation layers.
Do not claim offline tests establish headset acceptance. Preserve open issues until
observed acceptance, and follow the active A/B validation sequence in the architecture doc.

For launcher work read ui-kit/launcher/OWNER_REQUIREMENTS.md and EXTENDING_THE_THEME.md.
Existing live INI values win. Inspection, opening and installing must not rewrite settings;
only explicitly saved edits may patch their keys. Preserve unknown keys and calibration.
