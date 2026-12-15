#include<bits/stdc++.h>
using namespace std;
#define int long long
int inf = 1e18;

void solve() {
    int n,m;cin >> n >> m;
    vector<int> c(n);
    for(auto &i:c) {
        cin >> i;
    }
    vector<int> dp(m+1,1e18);
    dp[0] = 0;
    for(int i = 0;i < m;i++) {
        for(auto j:c) {
            if(j+i <= m) {
                dp[j+i] = min(dp[j+i],dp[i]+1);
            }
        }
    }
    if(dp[m] == inf) dp[m] = -1;
    cout << dp[m] << endl;
}
signed main() {
    solve();
}