import Link from "next/link";
import { ArrowRight, GitBranch, Zap, BookOpen } from "lucide-react";
import Image from "next/image";

export default function Home() {
  return (
    <main
      style={{
        minHeight: "100vh",
        background: "var(--fd-color-canvas)",
        color: "var(--fd-color-foreground)",
      }}
    >
      {/* Hero */}
      <section
        style={{
          display: "flex",
          flexDirection: "column",
          alignItems: "center",
          justifyContent: "center",
          padding: "3rem 1.5rem 3rem",
          textAlign: "center",
          maxWidth: "720px",
          margin: "0 auto",
        }}
      >
        <div
          style={{
            width: "64px",
            height: "64px",
            marginBottom: "1.25rem",
            borderRadius: "14px",
            background: "var(--fd-color-muted)",
            display: "flex",
            alignItems: "center",
            justifyContent: "center",
            boxShadow: "0 10px 24px -10px rgba(0,0,0,0.4)",
          }}
        >
          <Image
            src="/assets/joe-logo.svg"
            alt="Joe logo"
            width={42}
            height={42}
            style={{ display: "block" }}
          />
        </div>

        <h1
          style={{
            fontFamily: "var(--font-bebas)",
            fontSize: "clamp(2.4rem, 6vw, 4rem)",
            letterSpacing: "0.02em",
            lineHeight: 1,
            margin: "0 0 1rem",
            color: "var(--fd-color-foreground)",
          }}
        >
          Joe
        </h1>

        <p
          style={{
            fontSize: "1.125rem",
            lineHeight: 1.6,
            color: "var(--fd-color-muted-foreground)",
            maxWidth: "520px",
            margin: "0 auto 2rem",
          }}
        >
          A systems language that reads like a book. Learn Joe from Hello World
          to a native web server, one chapter at a time.
        </p>

        <div
          style={{
            display: "flex",
            gap: "0.75rem",
            flexWrap: "wrap",
            justifyContent: "center",
          }}
        >
          <a
            href="https://github.com/josephT273/joe-lang"
            target="_blank"
            rel="noopener noreferrer"
            style={{
              display: "inline-flex",
              alignItems: "center",
              gap: "0.5rem",
              padding: "0.75rem 1.25rem",
              borderRadius: "10px",
              background: "var(--fd-color-accent)",
              color: "var(--fd-color-accent-foreground)",
              fontWeight: 600,
              textDecoration: "none",
              fontSize: "0.95rem",
            }}
          >
            GitHub
            <ArrowRight size={16} />
          </a>
          <Link
            href="/docs/learning-path"
            style={{
              display: "inline-flex",
              alignItems: "center",
              gap: "0.5rem",
              padding: "0.75rem 1.25rem",
              borderRadius: "10px",
              background: "var(--fd-color-foreground)",
              color: "var(--fd-color-canvas)",
              fontWeight: 600,
              textDecoration: "none",
              fontSize: "0.95rem",
            }}
          >
            Start learning
            <ArrowRight size={16} />
          </Link>

          <Link
            href="/docs/standard-library"
            style={{
              display: "inline-flex",
              alignItems: "center",
              gap: "0.5rem",
              padding: "0.75rem 1.25rem",
              borderRadius: "10px",
              background: "transparent",
              color: "var(--fd-color-foreground)",
              border: "1px solid var(--fd-color-border)",
              textDecoration: "none",
              fontSize: "0.95rem",
            }}
          >
            Browse the library
          </Link>
        </div>

        <p
          style={{
            marginTop: "2.5rem",
            fontSize: "0.85rem",
            color: "var(--fd-color-muted-foreground)",
            display: "flex",
            alignItems: "center",
            gap: "0.4rem",
            justifyContent: "center",
          }}
        >
          <GitBranch size={14} />
          10 chapters &middot; 15 standard-library modules
        </p>
      </section>

      {/* Features */}
      <section
        style={{
          padding: "4rem 1.5rem",
          maxWidth: "960px",
          margin: "0 auto",
        }}
      >
        <div
          style={{
            display: "grid",
            gridTemplateColumns: "repeat(auto-fit, minmax(260px, 1fr))",
            gap: "1.25rem",
          }}
        >
          {[
            {
              icon: <BookOpen size={24} />,
              title: "The Joe Book",
              desc: "A complete learning path from installation to a web mini-server capstone.",
            },
            {
              icon: <Zap size={24} />,
              title: "Ship real code",
              desc: "Each chapter ends with a working program. No filler, no skipped steps.",
            },
            {
              icon: <GitBranch size={24} />,
              title: "Standard library first",
              desc: "Core, I/O, collections, networking, JSON, and more. Taught in order.",
            },
          ].map((f) => (
            <div
              key={f.title}
              style={{
                padding: "1.25rem",
                borderRadius: "12px",
                background: "var(--fd-color-muted)",
                border: "1px solid var(--fd-color-border)",
              }}
            >
              <div
                style={{
                  color: "var(--fd-color-accent)",
                  marginBottom: "0.75rem",
                }}
              >
                {f.icon}
              </div>
              <h3 style={{ margin: "0 0 0.4rem", fontSize: "1.05rem" }}>
                {f.title}
              </h3>
              <p
                style={{
                  margin: 0,
                  color: "var(--fd-color-muted-foreground)",
                  lineHeight: 1.5,
                  fontSize: "0.92rem",
                }}
              >
                {f.desc}
              </p>
            </div>
          ))}
        </div>
      </section>

      {/* CTA */}
      <section
        style={{
          padding: "3rem 1.5rem",
          textAlign: "center",
        }}
      >
        <Link
          href="/docs"
          style={{
            display: "inline-flex",
            alignItems: "center",
            gap: "0.4rem",
            color: "var(--fd-color-accent)",
            fontWeight: 600,
            textDecoration: "none",
          }}
        >
          Read the book
          <ArrowRight size={16} />
        </Link>
      </section>
    </main>
  );
}
