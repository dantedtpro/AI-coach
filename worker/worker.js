// Cloudflare Worker: a tiny proxy so players need NO key and NO account.
// Your provider key lives only here (as a secret). The mod talks to this URL.
//
// Required env:  UPSTREAM_URL  (OpenAI-compatible /chat/completions URL of your provider)
//                UPSTREAM_KEY  (secret)    MODEL (model name)
// Optional:      RATE (KV namespace binding) for per-IP limits, LIMIT_PER_MIN (default 12)

const MAX_MESSAGES = 14;
const MAX_CHARS = 7000;

const json = (obj, status = 200) =>
  new Response(JSON.stringify(obj), { status, headers: { "content-type": "application/json" } });

export default {
  async fetch(request, env) {
    if (request.method !== "POST") return json({ error: { message: "POST only" } }, 405);

    // best-effort per-IP rate limit
    if (env.RATE) {
      const ip = request.headers.get("cf-connecting-ip") || "anon";
      const key = `rl:${ip}:${Math.floor(Date.now() / 60000)}`;
      const n = parseInt((await env.RATE.get(key)) || "0", 10) + 1;
      if (n > parseInt(env.LIMIT_PER_MIN || "12", 10)) return json({ error: { message: "rate limited" } }, 429);
      await env.RATE.put(key, String(n), { expirationTtl: 120 });
    }

    let body;
    try { body = await request.json(); } catch { return json({ error: { message: "bad json" } }, 400); }
    const msgs = body && Array.isArray(body.messages) ? body.messages : null;
    if (!msgs || msgs.length === 0 || msgs.length > MAX_MESSAGES) return json({ error: { message: "bad messages" } }, 400);

    let total = 0;
    const clean = [];
    for (const m of msgs) {
      if (!m || !["system", "user", "assistant"].includes(m.role) || typeof m.content !== "string") {
        return json({ error: { message: "bad message" } }, 400);
      }
      total += m.content.length;
      clean.push({ role: m.role, content: m.content });
    }
    if (total > MAX_CHARS) return json({ error: { message: "too long" } }, 413);

    const upstream = await fetch(env.UPSTREAM_URL, {
      method: "POST",
      headers: { "content-type": "application/json", authorization: `Bearer ${env.UPSTREAM_KEY}` },
      body: JSON.stringify({ model: env.MODEL, messages: clean, temperature: 0.4, max_tokens: 700, stream: false }),
    });
    return new Response(upstream.body, { status: upstream.status, headers: { "content-type": "application/json" } });
  },
};
