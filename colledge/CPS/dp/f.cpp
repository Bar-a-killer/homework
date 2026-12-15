#include<bits/stdc++.h>
using namespace std;
#define int long long
const int N = 1e6+4;
int mod = 1e9+7;
int dp[N] = {0};
signed main() {
    int n;cin >> n;
    for(int j = 1;j < 7;j++) {
        dp[j] = 1;
    }
    for(int i = 0;i <= n;i++) {
        for(int j = 1;j < 7;j++) {
            if(i >= j) {
                dp[i]=(dp[i-j]+dp[i])%mod;
            }
        }
    }
    cout << dp[n] << endl;
}