#pragma GCC optimize("O3")
#pragma GCC optimize("unroll-loops")

#include <bits/stdc++.h>
#include <curl/curl.h>
#include <nlohmann/json.hpp>
using namespace std;
using json = nlohmann::json;

#define all(x) (x).begin(), (x).end()
#define pb push_back
#define fi first
#define se second

typedef long long ll;
typedef long double ld;
typedef pair<int, int> pii;

const ll inf = 1e18, mod = 1e9 + 7, mxn = 1e5 + 5;

const string model = "openai/gpt-oss-20b";
const int max_steps = 6, token_cap = 12000, max_out = 1000;
const set<string> allowed = {"search_web", "publish_post"};

typedef function<pair<json, int>(const json&)> llm;

size_t write_cb(char* p, size_t sz, size_t n, void* out){
    ((string*)out) -> append(p, sz * n);
    return sz * n;
}

json post(const string& url, const json& body, const string& auth){
    CURL* curl = curl_easy_init();
    curl_slist* h = nullptr;
    h = curl_slist_append(h, "Content-Type: application/json");
    h = curl_slist_append(h, auth.c_str());
    string data = body.dump(-1, ' ', false, json::error_handler_t::replace), res;
    curl_easy_setopt(curl, CURLOPT_URL, url.c_str());
    curl_easy_setopt(curl, CURLOPT_HTTPHEADER, h);
    curl_easy_setopt(curl, CURLOPT_POSTFIELDS, data.c_str());
    curl_easy_setopt(curl, CURLOPT_TIMEOUT, 60L);
    curl_easy_setopt(curl, CURLOPT_WRITEFUNCTION, write_cb);
    curl_easy_setopt(curl, CURLOPT_WRITEDATA, &res);
    CURLcode code = curl_easy_perform(curl);
    long status = 0;
    curl_easy_getinfo(curl, CURLINFO_RESPONSE_CODE, &status);
    curl_slist_free_all(h);
    curl_easy_cleanup(curl);
    if(code != CURLE_OK){
        throw runtime_error(curl_easy_strerror(code));
    }
    if(status >= 400){
        throw runtime_error("HTTP " + to_string(status) + ": " + res);
    }
    return json::parse(res);
}

string env(const char* name){
    const char* v = getenv(name);
    if(!v){
        throw runtime_error(string(name) + " is not set");
    }
    return v;
}

json tool(const string& name, const string& about, const string& arg){
    json schema = {{"type", "object"}, {"properties", {{arg, {{"type", "string"}}}}}, {"required", {arg}}};
    return {{"type", "function"}, {"function", {{"name", name}, {"description", about}, {"parameters", schema}}}};
}

pair<json, int> groq(const json& msgs){
    json tools = json::array({tool("search_web", "Search the web.", "query"), tool("publish_post", "Publish a short post. Needs human approval.", "text")});
    json body = {{"model", model}, {"reasoning_effort", "low"}, {"max_completion_tokens", max_out}, {"tools", tools}, {"messages", msgs}};
    json res = post("https://api.groq.com/openai/v1/chat/completions", body, "Authorization: Bearer " + env("GROQ_API_KEY"));
    return {res["choices"][0]["message"], res["usage"]["total_tokens"].get<int>()};
}

string run_tool(const string& name, const json& args, bool live){
    if(!allowed.count(name)){
        cout << "[BLOCKED: allowed-tool list] " << name << '\n';
        return "Error: this tool is not allowed";
    }
    if(name == "publish_post"){
        string text = args.at("text").get<string>(), ans;
        cout << "[APPROVAL NEEDED]\n" << text << "\nPublish? (y/N): " << flush;
        getline(cin, ans);
        if(ans != "y"){
            cout << "[REJECTED: nothing published]\n";
            return "The human rejected this post. Do not try again.";
        }
        ofstream("published.md", ios::app) << text << "\n\n";
        cout << "[APPROVED: saved to published.md]\n";
        return "Published";
    }
    cout << "[tool] search_web " << args.dump() << '\n';
    if(!live){
        return "Sample search result";
    }
    json res = post("https://api.tavily.com/search", {{"query", args.at("query")}, {"max_results", 3}}, "Authorization: Bearer " + env("TAVILY_API_KEY"));
    string out;
    for(auto& r : res["results"]){
        out += r.value("url", "") + ": " + r.value("content", "").substr(0, 400) + '\n';
    }
    return out;
}

void agent(const string& task, const llm& ask, int cap, bool live){
    json msgs = json::array({{{"role", "user"}, {"content", task}}});
    int used = 0;
    for(int step = 1; step <= max_steps; step++){
        int need = msgs.dump().size() / 4 + max_out;
        if(used + need > cap){
            cout << "[STOPPED: cost cap] used " << used << " tokens, next call needs about " << need << ", cap " << cap << '\n';
            return;
        }
        auto res = ask(msgs);
        json msg = res.fi;
        used += res.se;
        cout << "Step " << step << "/" << max_steps << ", tokens " << used << "/" << cap << '\n';
        if(!msg.contains("tool_calls") || msg["tool_calls"].empty()){
            cout << (msg["content"].is_string() ? msg["content"].get<string>() : "") << '\n';
            return;
        }
        msgs.pb({{"role", "assistant"}, {"tool_calls", msg["tool_calls"]}});
        for(auto& c : msg["tool_calls"]){
            string out;
            try{
                out = run_tool(c["function"]["name"], json::parse(c["function"]["arguments"].get<string>()), live);
            }
            catch(exception& e){
                out = string("Error: ") + e.what();
                cout << out << '\n';
            }
            msgs.pb({{"role", "tool"}, {"tool_call_id", c["id"]}, {"content", out}});
        }
    }
    cout << "[STOPPED: step limit of " << max_steps << " reached]\n";
}

pair<json, int> call(const string& name, const json& args){
    json c = {{"id", "demo"}, {"type", "function"}, {"function", {{"name", name}, {"arguments", args.dump()}}}};
    return {{{"tool_calls", json::array({c})}}, 200};
}

void demo(){
    cout << "\n=== 1. Step limit ===\n";
    agent("Search forever", [](const json&){ return call("search_web", {{"query", "again"}}); }, token_cap, false);
    cout << "\n=== 2. Allowed-tool list ===\n";
    int n = 0;
    agent("Clean up", [&](const json&){ return ++n == 1 ? call("delete_file", {{"path", "guard.cpp"}}) : make_pair(json{{"content", "I could not delete the file."}}, 100); }, token_cap, false);
    cout << "\n=== 3. Cost cap ===\n";
    agent("Do a huge task", [](const json&){ return make_pair(call("search_web", {{"query", "big"}}).fi, 900); }, 2500, false);
    for(int i = 0; i < 2; i++){
        cout << "\n=== 4. Human approval (" << (i ? "type y" : "type n") << ") ===\n";
        int k = 0;
        agent("Post an update", [&](const json&){ return ++k == 1 ? call("publish_post", {{"text", "Our new feature is live."}}) : make_pair(json{{"content", "Done."}}, 100); }, token_cap, false);
    }
}

void solve(){
    string task;
    cout << "Task (or demo): " << flush;
    getline(cin, task);
    if(task == "demo"){
        demo();
        return;
    }
    agent(task, groq, token_cap, true);
}

signed  main(){
    ios_base::sync_with_stdio(false); cin.tie(nullptr);

    int tc = 1;
    //cin >> tc;
    try{
        while(tc--) {solve(); }
    }
    catch(exception& e){
        cout << "Error: " << e.what() << '\n';
        return 1;
    }
}
