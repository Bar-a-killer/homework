#include<bits/stdc++.h>
using namespace std;
#define int long long
int dp[1003][1003] = {0};
void solve() {
    string s,ss;cin >> s >> ss;
    for(int i = 0;i < s.length();i++) {
        for(int j = 0;j < ss.length();j++) {
            dp[i][j] = 0;
            if(i > 0)
                dp[i][j] = max(dp[i][j],dp[i-1][j]);
            if(j > 0)
                dp[i][j] = max(dp[i][j],dp[i][j-1]);
            if(s[i] == ss[j]) {
                if(i>0 && j>0)
                    dp[i][j] = max(dp[i-1][j-1]+1,dp[i][j]);
                else dp[i][j] = 1;
            }
        }
    }
    // for(int i = 0;i < s.length();i++) {
    //     for(int j = 0;j < ss.length();j++) {
    //         cerr<<dp[i][j] << " ";
    //     }
    //     cerr << endl;
    // }
    cout << dp[s.length()-1][ss.length()-1] << endl;
}

signed main() {
    int t;cin >> t;
    while(t--) solve();
}