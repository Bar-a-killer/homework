#include<bits/stdc++.h>
using namespace std;
#define int long long
#define piii pair<int,pair<int,int>>
set<int> edge[2004];
vector<int> ele;
set<int> sele;
struct DSU {
    vector<int> fa, sz;
    int cnt;
    DSU(int n) : fa(n), sz(n, 1), cnt(n) {
        iota(fa.begin(), fa.end(), 0);
    }
    int find(int x) {
        return fa[x] == x ? x : fa[x] = find(fa[x]);
    }
    bool same(int x, int y) {
        return find(x) == find(y);
    }
    bool merge(int x, int y) {
        x = find(x);
        y = find(y);
        if(x == y) return false;
        if(sz[x] < sz[y]) swap(x, y);
        fa[y] = x;
        sz[x] += sz[y];
        cnt--;
        return true;
    }
    int size(int x) {
        return sz[find(x)];
    }
};
pair<int,int> dfs(int fa,int now) {
    int ans = ele[now];
    int pos = now;
    if(sele.find(now) != sele.end()) return {0,-1};
    for(auto i : edge[now]) {
        if(i == fa) continue;
        auto r = dfs(now,i);
        if(ans > r.first) {
            ans = r.first;
            pos = r.second;
        }
    }
    return {ans,pos};
}
signed main() {
    int n;
    cin >> n;
    vector<pair<int,int>> pos(n);
    vector<int> k;
    for(int i = 0;i < n;i++) {
        int u,v;cin >> u >> v;
        pos[i].first = u;
        pos[i].second = v;
    }
    int elemin = 1e18;
    int minele = 0;
    for(int i = 0;i < n;i++) {
        int tmp;cin >> tmp;ele.push_back(tmp);
        if(elemin > tmp) {
            elemin = tmp;
            minele = i;
        }
    }
    for(int i = 0;i < n;i++) {int tmp;cin >> tmp;k.push_back(tmp);}
    priority_queue<piii,vector<piii>,greater<piii>> pq;
    for(int i = 0;i < n-1;i++) {
        for(int j = i+1;j < n;j++) {
            int abs1 = abs(pos[i].first-pos[j].first);
            int abs2 = abs(pos[i].second-pos[j].second);
            int kdiff = k[i]+k[j];
            pq.push({(abs1+abs2)*kdiff,{i,j}});
        }
    }
    vector<piii> pq2;
    int cost = 0;
    DSU dsu(n);
    while(!pq.empty()) {
        auto tp = pq.top();
        pq.pop();
        auto [u,v] = tp.second;
        if(!dsu.same(u,v)) {
            edge[u].insert(v);
            edge[v].insert(u);
            dsu.merge(u,v);
            pq2.push_back(tp);
        }
    }
    set<pair<int,int>> ans;
    pair<int,int> lgedge = pq2.back().second;
    int edgelg = pq2.back().first;
    while(!pq2.empty()) {
        auto r = pq2.back();
        int u = r.second.first;
        int v = r.second.second;
        pq2.pop_back();
        auto a = dfs(u,v);
        auto b = dfs(v,u);
        if(max(a.first,b.first) <= r.first) {
            if(a.second != -1) sele.insert(a.second);
            if(b.second != -1) sele.insert(b.second);
            cost += a.first + b.first;
            edge[u].erase(v);
            edge[v].erase(u);
        } else {
            ans.insert({u,v});
            cost += r.first;
        }
    }
    if(sele.empty()) {
        sele.insert(minele);
        cost += elemin;
    }
    cout << cost << endl;
    cout << sele.size() << endl;
    for(auto i : sele) {
        cout << i+1 << " ";
    }
    cout << endl;
    cout << ans.size() << endl;
    for(auto i : ans) {
        cout << i.first+1 << " " << i.second+1 << '\n';
    }

}
