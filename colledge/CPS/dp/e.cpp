#include<bits/stdc++.h>
using namespace std;
#define int long long

void solve() {
    int dp[5006] = {0};
    int num[5006] = {0};
    dp[0] = 1;
    int n;cin >> n;
    for(int i = 0;i < n;i++) {
        cin >> num[i];
        dp[i] = 1;
        for(int j = 0;j < i;j++) {
            if(num[j] < num[i]) {
                dp[i] = max(dp[i],dp[j]+1);
            }
        }
    }
    int ans = 0;
    for(auto i:dp) ans = max(ans,i);
    if(n == 0) ans = 0;
    cout << ans << endl;
}

signed main() {
    solve();
}