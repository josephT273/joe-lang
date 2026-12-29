# Joe Language Book

This is the human-first, agent-friendly documentation site for Joe, built with
`@farming-labs/docs` and Next.js.

## Run locally

```sh
pnpm install
pnpm dev
```

Open <http://localhost:3000/docs>.

## Validate

```sh
pnpm exec docs doctor --agent
pnpm exec docs sitemap generate --check
pnpm exec docs robots generate --check
pnpm build
```

The docs entry is configured in [`docs.config.tsx`](./docs.config.tsx) with
`entry: "docs"`. Content lives under [`app/docs`](./app/docs).

## Agent surfaces

The running site exposes:

- `/.well-known/agent.json`
- `/AGENTS.md`
- `/skill.md`
- `/llms.txt`
- `/llms-full.txt`
- `/sitemap.xml`
- `/sitemap.md`
- `/robots.txt`
- `/mcp`
- page Markdown routes such as `/docs/01-foundations/02-hello-world.md`

Important pages include hidden `<Agent>` contracts with files, commands,
verification, and recovery guidance. Human pages remain the canonical
learning material.
