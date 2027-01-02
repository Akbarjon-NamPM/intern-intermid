#pragma GCC optimize("O3")
#pragma GCC optimize("unroll-loops")

#include <bits/stdc++.h>
#include <curl/curl.h>
#include <nlohmann/json.hpp>
using namespace std;

#define all(x) (x).begin(), (x).end()
#define pb push_back
#define fi first
#define se second

typedef long long ll;
typedef long double ld;
typedef pair<int, int> pii;

const ll inf = 1e18, mod = 1e9 + 7, mxn = 2e5 + 5;

namespace guard{
#include "../quest2/guard.cpp"
}

using json = nlohmann::json;

const ld price_in = 0.17, price_out = 0.36;

const vector<pair<string, string>> tests = {
    {"Who co-founded Microsoft with Bill Gates?", "Allen"},
    {"What year was Google founded?", "1998"},
    {"In which country was IKEA founded?", "Sweden"},
    {"Who built the Apple I computer?", "Wozniak"},
    {"What is the capital of Uzbekistan?", "Tashkent"},
    {"In which city is Samsung Electronics headquartered?", "Suwon"},
    {"What year was Amazon founded?", "1994"},
    {"Which company owns Instagram?", "Meta"},
    {"What is Nike's famous slogan?", "Just Do It"},
    {"Which company makes the PlayStation?", "Sony"}
};

string norm(const string& s){
    string t;
    for(unsigned char c : s){
        if(isalnum(c)){
            t.pb(tolower(c));
        }
    }
    return t;
}

string csv(const string& s){
    string t = "\"";
    for(char c : s){
        if(c == '"'){
            t.pb('"');
        }
        t.pb(c);
    }
    return t + '"';
}

void solve(){
    guard::env("GROQ_API_KEY");
    guard::env("TAVILY_API_KEY");
    istringstream no_input;
    cin.rdbuf(no_input.rdbuf());
    ofstream out("results.csv");
    out << "case,question,expected,actual,correct,seconds,cost_usd\n";
    int n = tests.size(), good = 0;
    ld total_time = 0, total_cost = 0;
    for(int i = 0; i < n; i++){
        string q = tests[i].fi, want = tests[i].se, got;
        ld cost = 0, waited = 0;
        auto ask = [&](const json& msgs){
            json tools = json::array({guard::tool("search_web", "Search the web.", "query"), guard::tool("publish_post", "Publish a short post. Needs human approval.", "text")});
            json body = {{"model", guard::model}, {"reasoning_effort", "low"}, {"max_completion_tokens", guard::max_out}, {"tools", tools}, {"messages", msgs}};
            json res;
            for(int t = 0; ; t++){
                try{
                    res = guard::post("https://api.groq.com/openai/v1/chat/completions", body, "Authorization: Bearer " + guard::env("GROQ_API_KEY"));
                    break;
                }
                catch(exception& e){
                    if(t == 3 || string(e.what()).find("HTTP 429") == string::npos){
                        throw;
                    }
                    cout << "Rate limited, waiting 30 s\n" << flush;
                    this_thread::sleep_for(chrono::seconds(30));
                    waited += 30;
                }
            }
            json usage = res["usage"], msg = res["choices"][0]["message"];
            cost += (usage["prompt_tokens"].get<int>() * price_in + usage["completion_tokens"].get<int>() * price_out) / 1e6;
            if(msg["content"].is_string()){
                got = msg["content"].get<string>();
            }
            return make_pair(msg, usage["total_tokens"].get<int>());
        };
        cout << "\n=== Case " << i + 1 << ": " << q << " ===\n";
        auto start = chrono::steady_clock::now();
        try{
            guard::agent(q + " Use search_web, then answer in one sentence.", ask, guard::token_cap, true);
        }
        catch(exception& e){
            got = string("Error: ") + e.what();
            cout << got << '\n';
        }
        ld secs = chrono::duration<ld>(chrono::steady_clock::now() - start).count() - waited;
        bool ok = got.rfind("Error:", 0) != 0 && norm(got).find(norm(want)) != string::npos;
        good += ok;
        total_time += secs;
        total_cost += cost;
        out << i + 1 << ',' << csv(q) << ',' << csv(want) << ',' << csv(got) << ',' << ok << ',' << fixed << setprecision(2) << secs << ',' << setprecision(6) << cost << '\n' << flush;
        cout << (ok ? "PASS" : "FAIL") << '\n';
    }
    cout << fixed << "\nAccuracy: " << good << '/' << n << '\n';
    cout << "Average time: " << setprecision(2) << total_time / n << " s\n";
    cout << "Average cost: $" << setprecision(6) << total_cost / n << '\n';
}

signed  main(){
    ios_base::sync_with_stdio(false); cin.tie(nullptr);

    int tc = 1;
    // cin >> tc;
    while(tc--) {solve(); }
}
