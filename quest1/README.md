# Business research agent

Takes a business name, searches public sources and writes a short cited brief to `brief.md`.

## How it works
1. Runs 4 web searches with Tavily: products, customers, online presence, news and reviews.
2. Numbers the results and sends them to the model (Groq, free plan).
3. The model returns claims, each with a source number and an exact quote.
4. The program checks that the quote really appears in that source. If not, the claim is marked **[UNVERIFIED]**.
5. Source links come from the search results, never from the model.

The quote check shows that the text exists in the source, not that the source is correct, so read the links.

## Run
    export GROQ_API_KEY="your-key"
    g++ -std=c++17 research.cpp -o research -lcurl
    ./research

`TAVILY_API_KEY` is optional. Without it the program uses Tavily's keyless mode, which has usage limits.
