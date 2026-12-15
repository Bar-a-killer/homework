#include<bits/stdc++.h>
using namespace std;
#define int long long

void solve() {
    int n,W;cin >> n >> W;
    vector<int> dp(W+1,0);
    vector<pair<int,int> > item(n);
    for(auto &i:item) cin >> i.first >> i.second;
    for(auto [w,v]:item) {
        for(int i = W;i >= 0;i--) {
            if(i+w <= W) {
                dp[i+w] = max(dp[i+w],dp[i]+v);
            }
        }
    }
    cout << dp[W] << endl;
}

signed main() {
    solve();
}
