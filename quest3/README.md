# Agent evaluation

Runs the quest 2 agent on 10 questions and saves `results.csv`.

- Accuracy: a case passes if the final answer contains the expected text (case and punctuation ignored).
- Time: seconds per task, without rate-limit waiting.
- Cost: Groq list price for gpt-oss-20b ($0.17 input, $0.36 output per 1M tokens). Search cost is not included.

The questions are easy, well-known facts, so this is a basic check, not a hard benchmark.

## Run
    export GROQ_API_KEY="your-key"
    export TAVILY_API_KEY="your-key"
    g++ -std=c++17 eval.cpp -o eval -lcurl
    ./eval
