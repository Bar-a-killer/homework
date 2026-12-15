#include<bits/stdc++.h>
using namespace std;
#define int long long

signed main() {
    int n;
    cin >> n;
    int ans = 0;
    priority_queue<int, vector<int>, greater<int>> dt;
    dt.push(1e18);

    for(int i = 0;i < n;i++) {
        int tmp;
        cin >> tmp;

        if(dt.top() < tmp) {
            ans += tmp - dt.top();
            dt.pop();
            dt.push(tmp);
        }
        dt.push(tmp);
    }
    cout << ans << endl;
}
