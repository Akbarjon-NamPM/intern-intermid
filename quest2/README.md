# Agent with guardrails

A small research-and-post agent with 4 limits enforced in code, so the model cannot override them.

| Guardrail | Rule |
|---|---|
| Step limit | At most 6 model calls per task |
| Allowed-tool list | Only `search_web` and `publish_post` can run |
| Cost cap | Token budget of 12,000, checked before each call using an estimate |
| Human approval | Nothing is published unless a person types `y` |

"Publishing" here means appending to `published.md`; no social account is connected.

## Run
    g++ -std=c++17 guard.cpp -o guard -lcurl
    ./guard

Type `demo` to see each guardrail, or type a real task (needs `GROQ_API_KEY` and `TAVILY_API_KEY`).

The demo uses a scripted model, so each limit triggers reliably and costs nothing. The guardrail code is the same as in real runs. See `demo.txt` for the output.
