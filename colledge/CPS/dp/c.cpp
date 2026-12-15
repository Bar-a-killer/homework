#include<bits/stdc++.h>
using namespace std;
#define int long long
int mod = 1e9+7;
int dp[1000][1000] = {0};
void solve() {
    int n;cin >> n;
    dp[0][0] = 1;
    char tmp;
    for(int i = 0;i < n;i++) {
        for(int j = 0;j < n;j++) {
            cin >> tmp;

            if(tmp == '*') {
                if(!(i|j)) {cout << 0 << endl;return;}
                continue;
            }
            if(j > 0)
                dp[i][j] = (dp[i][j-1]+dp[i][j])%mod;
            if(i > 0)
                dp[i][j] = (dp[i-1][j]+dp[i][j])%mod;
        }
    }
    
    cout << dp[n-1][n-1] << endl;
}

signed main() {
    solve();
}