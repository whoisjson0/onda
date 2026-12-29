# onda

onda is a powerful engine for video and images

_onda is free to use/fork, just point your agents at it and have it read the CLAUDE.md or the AGENTS.md file to learn more_


## Install

```bash
curl -fsSL https://raw.githubusercontent.com/whoisjson0/onda/main/install.sh | bash
```

It gets a C compiler, make and ffmpeg where they are missing (Debian, Ubuntu, Mac with Homebrew), builds onda in
`~/.onda`, puts `onda` on the PATH and draws one picture as a proof. Run it again to update.

### For cloud coding agents

In Claude Code, under "New cloud environment":

| Field | What to enter |
| --- | --- |
| Network access | Limited |
| Allowed domains | nothing |
| Allow package managers | on |
| Setup script | the two lines below |
| Environment variables | nothing |

```bash
#!/bin/bash
curl -fsSL https://raw.githubusercontent.com/whoisjson0/onda/main/install.sh | bash
```

Every new session in that environment then has `onda`, whatever repository it works on. Other cloud agents take the
same lines as their setup script or in a Dockerfile, if they run Debian or Ubuntu. Then tell the agent:

> Make a film with onda. Read ~/.onda/CLAUDE.md first, then `onda guide work`.

Options such as another folder or a fixed version: `curl -fsSL .../install.sh | bash -s -- --help`.
