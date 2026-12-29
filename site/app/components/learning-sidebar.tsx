"use client";

import Link from "next/link";
import { usePathname } from "next/navigation";
import type { SidebarComponentProps } from "@farming-labs/docs";

type SidebarLink = {
  label: string;
  href: string;
};

const chapters: SidebarLink[] = [
  { label: "Install Joe", href: "/docs/learning-path/01-installation" },
  { label: "Hello World", href: "/docs/learning-path/02-hello-world" },
  { label: "Projects and the CLI", href: "/docs/learning-path/03-projects" },
  { label: "Bindings and types", href: "/docs/learning-path/04-bindings-and-types" },
  { label: "Functions and expressions", href: "/docs/learning-path/05-functions" },
  { label: "Control flow", href: "/docs/learning-path/06-control-flow" },
  { label: "Structs and modules", href: "/docs/learning-path/07-structs-and-modules" },
  { label: "Ownership and borrowing", href: "/docs/learning-path/08-ownership" },
  { label: "Build, test, and debug", href: "/docs/learning-path/09-build-test-debug" },
  { label: "Web mini-server capstone", href: "/docs/learning-path/10-web-mini-server" },
];

const standardLibrary: SidebarLink[] = [
  { label: "std.core", href: "/docs/learning-path/12-core" },
  { label: "std.io", href: "/docs/learning-path/13-io" },
  { label: "std.strings", href: "/docs/learning-path/14-strings" },
  { label: "std.collections", href: "/docs/learning-path/15-collections" },
  { label: "std.fs and std.path", href: "/docs/learning-path/16-filesystem" },
  { label: "std.os", href: "/docs/learning-path/17-operating-system" },
  {
    label: "std.testing, std.time, std.math, and std.logging",
    href: "/docs/learning-path/18-testing-time-math-logging",
  },
  { label: "std.net and std.http", href: "/docs/learning-path/19-networking-http" },
  { label: "std.json", href: "/docs/learning-path/20-json" },
  { label: "std.crypto", href: "/docs/learning-path/21-crypto" },
  { label: "std.sync and std.thread", href: "/docs/learning-path/22-sync-thread" },
  { label: "Database adapters", href: "/docs/learning-path/23-database-adapters" },
  { label: "Custom allocators", href: "/docs/learning-path/24-allocators" },
  { label: "GUI bindings", href: "/docs/learning-path/25-gui" },
  { label: "WebAssembly support", href: "/docs/learning-path/26-webassembly" },
];

function SidebarItem({
  item,
  nested = false,
  pathname,
}: {
  item: SidebarLink;
  nested?: boolean;
  pathname: string;
}) {
  const active = pathname === item.href;

  return (
    <li>
      <Link
        href={item.href}
        aria-current={active ? "page" : undefined}
        style={{
          display: "block",
          borderRadius: 6,
          color: "var(--color-fd-foreground)",
          fontSize: "0.875rem",
          fontWeight: active ? 600 : 400,
          marginLeft: nested ? "0.75rem" : 0,
          opacity: active ? 1 : 0.78,
          padding: "0.4rem 0.75rem",
          background: active ? "var(--color-fd-accent)" : "transparent",
          textDecoration: "none",
        }}
      >
        {item.label}
      </Link>
    </li>
  );
}

export function LearningSidebar({}: SidebarComponentProps) {
  const pathname = usePathname();

  return (
    <nav aria-label="Joe Book navigation" style={{ maxHeight: "100%", overflowY: "auto" }}>
      <ul style={{ listStyle: "none", margin: 0, padding: 0 }}>
        <SidebarItem item={{ label: "The Joe Book", href: "/docs" }} pathname={pathname} />
        <li style={{ marginTop: "0.75rem" }}>
          <Link
            href="/docs/learning-path"
            style={{
              display: "block",
              color: "var(--color-fd-foreground)",
              fontSize: "0.875rem",
              fontWeight: 700,
              padding: "0.4rem 0.75rem",
              textDecoration: "none",
            }}
          >
            Learning Path
          </Link>
          <ul style={{ listStyle: "none", margin: 0, padding: 0 }}>
            {chapters.map((item) => (
              <SidebarItem key={item.href} item={item} nested pathname={pathname} />
            ))}
          </ul>
        </li>
        <li style={{ marginTop: "0.75rem" }}>
          <Link
            href="/docs/learning-path/11-standard-library"
            style={{
              display: "block",
              color: "var(--color-fd-foreground)",
              fontSize: "0.875rem",
              fontWeight: 700,
              padding: "0.4rem 0.75rem",
              textDecoration: "none",
            }}
          >
            Standard Library
          </Link>
          <ul style={{ listStyle: "none", margin: 0, padding: 0 }}>
            {standardLibrary.map((item) => (
              <SidebarItem key={item.href} item={item} nested pathname={pathname} />
            ))}
          </ul>
        </li>
      </ul>
    </nav>
  );
}
