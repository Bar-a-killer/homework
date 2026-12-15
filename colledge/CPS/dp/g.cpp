#include<bits/stdc++.h>
using namespace std;
#define int long long
#define endl "\n"
int mod = 1e9+7;

int dp[1000005] = {0};
void solve() {
    int n,m;cin >> n >> m;
    vector<int> c(n);
    for(auto &i:c) {
        cin >> i;
    }
    dp[0] = 1;
    sort(c.begin(),c.end());
    for(int i = 0;i < m;i++) {
        for(auto j:c) {
            if(j+i <= m) {
                dp[i+j] += dp[i];
                if(dp[i+j] >= mod) dp[i+j] -= mod;
            } else break;
        }
    }
    cout << dp[m] << endl;
}
signed main() {
    ios::sync_with_stdio(0),cin.tie(0);
    solve();
}