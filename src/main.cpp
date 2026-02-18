// Simplified Bookstore Management System (in-memory)
#include <bits/stdc++.h>
using namespace std;

struct Account {
    string user_id;
    string password;
    int privilege{1};
    string username;
};

struct Book {
    string isbn;
    string name;
    string author;
    vector<string> keywords; // keep input order
    double price{0.0};
    long long stock{0};
};

struct Transaction { double income{0.0}, expenditure{0.0}; };

static inline string trim(const string &s){ size_t i=0,j=s.size(); while(i<j && isspace((unsigned char)s[i])) ++i; while(j>i && isspace((unsigned char)s[j-1])) --j; return s.substr(i,j-i);} 

// Tokenize line by spaces, preserving quoted strings
static vector<string> tokenize(const string &line){
    vector<string> out; string cur; bool inq=false; for(char c: line){
        if(inq){ cur.push_back(c); if(c=='"') inq=false; }
        else{
            if(c=='"'){ inq=true; cur.push_back(c);} 
            else if(isspace((unsigned char)c)){ if(!cur.empty()){ out.push_back(cur); cur.clear(); } }
            else cur.push_back(c);
        }
    }
    if(!cur.empty()) out.push_back(cur);
    return out;
}

static bool is_valid_user_string(const string &s){ if(s.size()>30) return false; for(char c: s){ if(!(isalnum((unsigned char)c)||c=='_')) return false; } return true; }
static bool is_valid_priv(const string &s){ return s.size()==1 && (s=="1"||s=="3"||s=="7"); }
static bool parse_int(const string &s, long long &v){ if(s.empty()) return false; for(char c: s) if(!isdigit((unsigned char)c)) return false; try{ v=stoll(s);}catch(...){return false;} return true; }
static bool parse_price(const string &s, double &v){ if(s.empty()) return false; int dots=0; for(char c: s){ if(c=='.') ++dots; else if(!isdigit((unsigned char)c)) return false; } if(dots>1) return false; try{ v=stod(s);}catch(...){return false;} return true; }

int main(){
    ios::sync_with_stdio(false); cin.tie(nullptr);
    unordered_map<string, Account> accounts;
    map<string, Book> books; // sorted by ISBN for show
    vector<Account> login; vector<string> selected; // aligned with login
    vector<Transaction> txs;

    // Initialize root
    accounts["root"] = Account{ "root", "sjtu", 7, "root" };

    string raw;
    while(getline(cin, raw)){
        string line = trim(raw); if(line.empty()) continue;
        vector<string> t = tokenize(line); if(t.empty()) continue;
        string cmd = t[0];
        auto cur_priv = [&](){ return login.empty()?0:login.back().privilege; };
        auto invalid = [&](){ cout << "Invalid\n"; };

        if(cmd=="quit"||cmd=="exit") break;
        else if(cmd=="su"){
            if(t.size()<2||t.size()>3){ invalid(); continue; }
            string uid=t[1]; if(!is_valid_user_string(uid)){ invalid(); continue; }
            auto it = accounts.find(uid); if(it==accounts.end()){ invalid(); continue; }
            bool need_pwd = !(cur_priv()>it->second.privilege);
            if(t.size()==2){ if(need_pwd){ invalid(); continue; } }
            else{ if(t[2]!=it->second.password){ invalid(); continue; } }
            login.push_back(it->second); selected.push_back(string());
        }
        else if(cmd=="logout"){
            if(cur_priv()<1 || login.empty()){ invalid(); continue; }
            login.pop_back(); selected.pop_back();
        }
        else if(cmd=="register"){
            if(t.size()!=4){ invalid(); continue; }
            string uid=t[1], pwd=t[2], uname=t[3];
            if(!is_valid_user_string(uid) || !is_valid_user_string(pwd) || uname.size()>30){ invalid(); continue; }
            if(accounts.count(uid)){ invalid(); continue; }
            accounts[uid] = Account{uid,pwd,1,uname};
        }
        else if(cmd=="passwd"){
            if(cur_priv()<1 || (t.size()!=3 && t.size()!=4)){ invalid(); continue; }
            auto it=accounts.find(t[1]); if(it==accounts.end()){ invalid(); continue; }
            bool can_omit = (cur_priv()==7);
            if(t.size()==3){ if(!can_omit || !is_valid_user_string(t[2])){ invalid(); continue; } it->second.password=t[2]; }
            else{ if(t[2]!=it->second.password || !is_valid_user_string(t[3])){ invalid(); continue; } it->second.password=t[3]; }
        }
        else if(cmd=="useradd"){
            if(cur_priv()<3 || t.size()!=5){ invalid(); continue; }
            string uid=t[1], pwd=t[2], privs=t[3], uname=t[4];
            if(!is_valid_user_string(uid) || !is_valid_user_string(pwd) || !is_valid_priv(privs) || uname.size()>30){ invalid(); continue; }
            int p = privs[0]-'0'; if(p>=cur_priv()) { invalid(); continue; }
            if(accounts.count(uid)){ invalid(); continue; }
            accounts[uid] = Account{uid,pwd,p,uname};
        }
        else if(cmd=="delete"){
            if(cur_priv()<7 || t.size()!=2){ invalid(); continue; }
            auto it=accounts.find(t[1]); if(it==accounts.end()){ invalid(); continue; }
            bool in_stack=false; for(auto &a: login){ if(a.user_id==t[1]){ in_stack=true; break; } }
            if(in_stack){ invalid(); continue; }
            accounts.erase(it);
        }
        else if(cmd=="select"){
            if(cur_priv()<3 || t.size()!=2){ invalid(); continue; }
            string isbn=t[1]; if(isbn.size()>20){ invalid(); continue; }
            if(!books.count(isbn)) books[isbn]=Book{isbn};
            selected.back()=isbn;
        }
        else if(cmd=="modify"){
            if(cur_priv()<3 || selected.empty() || selected.back().empty() || t.size()<2){ invalid(); continue; }
            string cur_isbn = selected.back(); Book &bk = books[cur_isbn];
            bool seen_isbn=false, seen_name=false, seen_author=false, seen_keyword=false, seen_price=false;
            string new_isbn=cur_isbn, new_name=bk.name, new_author=bk.author; vector<string> new_kw=bk.keywords; double new_price=bk.price;
            auto fail=[&](){ invalid(); };
            for(size_t i=1;i<t.size();++i){ string opt=t[i];
                if(opt.rfind("-ISBN=",0)==0){ if(seen_isbn){ fail(); goto APPLY; } seen_isbn=true; string v=opt.substr(6);
                    if(v.empty()||v.size()>20||v==cur_isbn||books.count(v)){ fail(); goto APPLY; } new_isbn=v; }
                else if(opt.rfind("-name=",0)==0){ if(seen_name){ fail(); goto APPLY; } seen_name=true; string v=opt.substr(6);
                    if(v.size()<2||v.front()!='"'||v.back()!='"'){ fail(); goto APPLY; } v=v.substr(1,v.size()-2); if(v.empty()||v.size()>60){ fail(); goto APPLY; } new_name=v; }
                else if(opt.rfind("-author=",0)==0){ if(seen_author){ fail(); goto APPLY; } seen_author=true; string v=opt.substr(8);
                    if(v.size()<2||v.front()!='"'||v.back()!='"'){ fail(); goto APPLY; } v=v.substr(1,v.size()-2); if(v.empty()||v.size()>60){ fail(); goto APPLY; } new_author=v; }
                else if(opt.rfind("-keyword=",0)==0){ if(seen_keyword){ fail(); goto APPLY; } seen_keyword=true; string v=opt.substr(9);
                    if(v.size()<2||v.front()!='"'||v.back()!='"'){ fail(); goto APPLY; } v=v.substr(1,v.size()-2); if(v.empty()||v.size()>60){ fail(); goto APPLY; }
                    vector<string> segs; unordered_set<string> uniq; string cur; for(size_t j=0;j<=v.size();++j){ if(j==v.size()||v[j]=='|'){ if(cur.empty()||uniq.count(cur)){ fail(); goto APPLY; } uniq.insert(cur); segs.push_back(cur); cur.clear(); } else cur.push_back(v[j]); }
                    new_kw=segs; }
                else if(opt.rfind("-price=",0)==0){ if(seen_price){ fail(); goto APPLY; } seen_price=true; double pv; string v=opt.substr(7); if(!parse_price(v,pv)){ fail(); goto APPLY; } new_price=pv; }
                else { fail(); goto APPLY; }
            }
            {
                if(new_isbn!=cur_isbn){ Book moved=bk; moved.isbn=new_isbn; books.erase(cur_isbn); books[new_isbn]=moved; selected.back()=new_isbn; bk=books[new_isbn]; }
                bk.name=new_name; bk.author=new_author; bk.keywords=new_kw; bk.price=new_price;
            }
            APPLY: ;
        }
        else if(cmd=="import"){
            if(cur_priv()<3 || selected.empty() || selected.back().empty() || t.size()!=3){ invalid(); continue; }
            long long qty; double total; if(!parse_int(t[1],qty) || !parse_price(t[2],total) || qty<=0 || total<=0.0){ invalid(); continue; }
            Book &bk = books[selected.back()]; bk.stock += qty; txs.push_back(Transaction{0.0,total});
        }
        else if(cmd=="buy"){
            if(cur_priv()<1 || t.size()!=3){ invalid(); continue; }
            long long qty; if(!parse_int(t[2],qty) || qty<=0){ invalid(); continue; }
            auto it=books.find(t[1]); if(it==books.end()){ invalid(); continue; }
            Book &bk = it->second; if(bk.stock<qty){ invalid(); continue; }
            bk.stock-=qty; double total=bk.price*(double)qty; txs.push_back(Transaction{total,0.0}); cout.setf(std::ios::fixed); cout<<setprecision(2)<<total<<"\n";
        }
        else if(cmd=="show"){
            // show finance
            if(t.size()>=2 && t[1]=="finance"){
                if(cur_priv()<7){ invalid(); continue; }
                if(t.size()==2){ double inc=0.0, exp=0.0; for(auto &x: txs){ inc+=x.income; exp+=x.expenditure; } cout.setf(std::ios::fixed); cout<<"+ "<<setprecision(2)<<inc<<" - "<<setprecision(2)<<exp<<"\n"; }
                else if(t.size()==3){ long long cnt; if(!parse_int(t[2],cnt)){ invalid(); continue; } if(cnt==0){ cout<<"\n"; continue; } if(cnt>(long long)txs.size()){ invalid(); continue; } double inc=0.0, exp=0.0; for(size_t i=txs.size()-cnt;i<txs.size();++i){ inc+=txs[i].income; exp+=txs[i].expenditure; } cout.setf(std::ios::fixed); cout<<"+ "<<setprecision(2)<<inc<<" - "<<setprecision(2)<<exp<<"\n"; }
                else { invalid(); }
                continue;
            }
            if(cur_priv()<1){ invalid(); continue; }
            if(t.size()==1){ if(books.empty()){ cout<<"\n"; continue; } for(auto &kv: books){ const Book &b=kv.second; string kw; for(size_t i=0;i<b.keywords.size();++i){ if(i) kw.push_back('|'); kw+=b.keywords[i]; } cout.setf(std::ios::fixed); cout<<b.isbn<<'\t'<<b.name<<'\t'<<b.author<<'\t'<<kw<<'\t'<<setprecision(2)<<b.price<<'\t'<<b.stock<<"\n"; } }
            else if(t.size()==2){ string opt=t[1]; bool by_isbn=false, by_name=false, by_author=false, by_keyword=false; string v;
                if(opt.rfind("-ISBN=",0)==0){ by_isbn=true; v=opt.substr(6);} else if(opt.rfind("-name=",0)==0){ by_name=true; v=opt.substr(6);} else if(opt.rfind("-author=",0)==0){ by_author=true; v=opt.substr(8);} else if(opt.rfind("-keyword=",0)==0){ by_keyword=true; v=opt.substr(9);} else { invalid(); continue; }
                if(by_name||by_author||by_keyword){ if(v.size()<2||v.front()!='"'||v.back()!='"'){ invalid(); continue; } v=v.substr(1,v.size()-2); if(v.empty()){ invalid(); continue; } }
                else { if(v.empty()){ invalid(); continue; } }
                if(by_keyword && v.find('|')!=string::npos){ invalid(); continue; }
                bool any=false; for(auto &kv: books){ const Book &b=kv.second; bool ok=false; if(by_isbn) ok=(b.isbn==v); else if(by_name) ok=(b.name==v); else if(by_author) ok=(b.author==v); else if(by_keyword){ for(auto &seg: b.keywords){ if(seg==v){ ok=true; break; } } } if(ok){ any=true; string kw; for(size_t i=0;i<b.keywords.size();++i){ if(i) kw.push_back('|'); kw+=b.keywords[i]; } cout.setf(std::ios::fixed); cout<<b.isbn<<'\t'<<b.name<<'\t'<<b.author<<'\t'<<kw<<'\t'<<setprecision(2)<<b.price<<'\t'<<b.stock<<"\n"; } }
                if(!any) cout<<"\n";
            }
            else { invalid(); continue; }
        }
        else if(cmd=="log"||cmd=="report"){
            if(cur_priv()<7){ invalid(); continue; }
            // no output
        }
        else{ invalid(); }
    }
    return 0;
}

