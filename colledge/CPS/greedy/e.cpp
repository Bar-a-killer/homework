#include<bits/stdc++.h>
using namespace std;
#define int long long

signed main() {
    int n;
    cin >> n;
    int buypos = 0;
    int ans = 0;
    vector<int> dt(n);
    dt.push_back(1e18);
    for(int i = 0;i < n;i++) {
        int tmp;cin >> tmp;
        dt.push_back(tmp);
    }
    dt.push_back(-1);
    for(int i = 1;i < n+2;i ++) {
        if(dt[i] < dt[i-1]) {
            if(dt[i]-dt[buypos] > 0) {
                ans = ans + dt[i]-dt[buypos];
                cout << buypos << " " << i << endl;
            }
            buypos = i;
        } 
    }
    cout << ans << endl;
}
