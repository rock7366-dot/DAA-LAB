// CAMPUSFLOW FACULTY-FIRST SCHEDULER - PROJECT B
// C++17 backend, HTTP API, Greedy and Backtracking scheduling.
// Build (Windows MinGW): g++ -std=c++17 -O2 Smart_Campus.cpp -o Smart_Campus.exe -lws2_32
// Run: .\Smart_Campus.exe
// Browser: http://127.0.0.1:8765/dashboard.html
// No Python required.

#include <algorithm>
#include <chrono>
#include <climits>
#include <tuple>
#include <cstdlib>
#include <cstring>
#include <fstream>
#include <iostream>
#include <map>
#include <set>
#include <sstream>
#include <stdexcept>
#include <string>
#include <vector>
#ifdef _WIN32
#include <winsock2.h>
#include <ws2tcpip.h>
#pragma comment(lib,"Ws2_32.lib")
using Socket=SOCKET;
#else
#include <arpa/inet.h>
#include <netinet/in.h>
#include <sys/socket.h>
#include <unistd.h>
using Socket=int;
#define INVALID_SOCKET (-1)
#define SOCKET_ERROR (-1)
#endif
using namespace std;

// ==================================================================
// 01  DATA MODELS
// ==================================================================
struct Course {
    string name,teacher,section;
    int students,sessions;
};
struct Room {
    string name;
    int capacity;
};
struct Assignment {
    int course,room,slot;
};
vector<Course> courses;
vector<Room> rooms;
vector<Assignment> timetable;
constexpr int PERIODS_PER_DAY = 7;
constexpr int TOTAL_SLOTS = 35;
const string days[]={
    "Mon","Tue","Wed","Thu","Fri"
}, times[]={
    "09:00","10:00","11:00","12:00","14:00","15:00","16:00"
};

// ==================================================================
// 02  CSV PARSING AND INPUT VALIDATION
// ==================================================================
string trim(string s){
    size_t a=s.find_first_not_of(" \r\n\t"),b=s.find_last_not_of(" \r\n\t");
    return a==string::npos?"":s.substr(a,b-a+1);
}
vector<string> fields(const string& s){
    vector<string> v;
    string f;
    bool quoted=false;
    for(size_t i=0;i<s.size();++i){
        char c=s[i];
        if(c=='"'){
            if(quoted&&i+1<s.size()&&s[i+1]=='"'){
                f+='"';
                ++i;
            }else quoted=!quoted;
        }else if(c==','&&!quoted){
            v.push_back(trim(f));
            f.clear();
        }else f+=c;
    }
    if(quoted)throw runtime_error("Unclosed CSV quote");
    v.push_back(trim(f));
    return v;
}
int positive(string s){
    s=trim(s);
    size_t used=0;
    int n=stoi(s,&used);
    if(used!=s.size()||n<=0)throw runtime_error("Invalid positive integer: "+s);
    return n;
}
vector<vector<string>> parseCSV(string raw,vector<string> header){
    istringstream in(raw);
    string line;
    if(!getline(in,line))throw runtime_error("CSV is empty");
    if(line.size()>=3&&(unsigned char)line[0]==239&&(unsigned char)line[1]==187&&(unsigned char)line[2]==191)line.erase(0,3);
    if(fields(line)!=header)throw runtime_error("Expected CSV header: "+header[0]);
    vector<vector<string>> data;
    while(getline(in,line)){
        if(trim(line).empty())continue;
        auto f=fields(line);
        if(f.size()!=header.size())throw runtime_error("Invalid CSV column count");
        data.push_back(f);
    }
    if(data.empty())throw runtime_error("CSV contains no rows");
    return data;
}

// ==================================================================
// 03  CSV IMPORT AND SAMPLE DATA
// ==================================================================
void importCourses(const string& raw){
    vector<Course> next;
    for(auto f:parseCSV(raw,{
        "course","teacher","section","students","sessions"
    }
    )){
        if(f[0].empty()||f[1].empty()||f[2].empty())throw runtime_error("Empty course/teacher/section");
        int n=positive(f[4]);
        if(n>5)throw runtime_error("Maximum 5 sessions per course");
        next.push_back({
            f[0],f[1],f[2],positive(f[3]),n
        }
        );
    }
    courses=move(next);
    timetable.clear();
}
void importRooms(const string& raw){
    vector<Room> next;
    set<string> names;
    for(auto f:parseCSV(raw,{
        "room","capacity"
    }
    )){
        if(f[0].empty()||!names.insert(f[0]).second)throw runtime_error("Empty or duplicate room");
        next.push_back({
            f[0],positive(f[1])
        }
        );
    }
    rooms=move(next);
    timetable.clear();
}
void sample(){
    importCourses("course,teacher,section,students,sessions\nDAA,Dr Sharma,CSE-A,45,3\nOS,Dr Singh,CSE-A,45,3\nDCN,Dr Gupta,CSE-A,45,2\nML,Dr Verma,CSE-A,45,2\nDBMS,Dr Sharma,CSE-B,38,3\nCN,Dr Gupta,CSE-B,38,2\n");
    importRooms("room,capacity\nA101,50\nB202,40\nLAB1,60\n");
}

// ==================================================================
// 04  CONSTRAINT VALIDATION AND SCHEDULING
// ==================================================================
bool fits(int c,int r,int slot,const vector<Assignment>& a){
    if(rooms[r].capacity<courses[c].students)return false;
    for(auto x:a){
        if(x.course==c&&x.slot/PERIODS_PER_DAY==slot/PERIODS_PER_DAY)return false;
        if(x.slot==slot&&(x.room==r||courses[x.course].teacher==courses[c].teacher||courses[x.course].section==courses[c].section))return false;
    }
    return true;
}
vector<int> order(){
    vector<int> o;
    for(int c=0;c<(int)courses.size();++c)for(int k=0;k<courses[c].sessions;++k)o.push_back(c);
    stable_sort(o.begin(),o.end(),[](int a,int b){
        return courses[a].students>courses[b].students;
    }
    );
    return o;
}
bool validate(){
    auto o=order();
    if(timetable.size()!=o.size())return false;
    vector<int> count(courses.size());
    vector<Assignment> seen;
    for(auto x:timetable){
        if(x.course<0||x.course>=(int)courses.size()||x.room<0||x.room>=(int)rooms.size()||x.slot<0||x.slot>=TOTAL_SLOTS||!fits(x.course,x.room,x.slot,seen))return false;
        seen.push_back(x);
        ++count[x.course];
    }
    for(int i=0;i<(int)courses.size();++i)if(count[i]!=courses[i].sessions)return false;
    return true;
}
// FACULTY-FIRST GREEDY: prioritize teachers with the most required sessions.
// Soft preferences: balanced faculty workload, fewer section gaps, room fit.
void greedy() {
    timetable.clear();
    const int D = 5, P = PERIODS_PER_DAY, S = TOTAL_SLOTS;
    map<string,int> teacherDemand;
    for(const auto& c : courses) teacherDemand[c.teacher] += c.sessions;
    vector<int> tasks = order();
    stable_sort(tasks.begin(),tasks.end(),[&](int a,int b){
        int da=teacherDemand[courses[a].teacher], db=teacherDemand[courses[b].teacher];
        if(da!=db) return da>db;
        return courses[a].students>courses[b].students;
    });
    vector<int> slotLoad(S,0);
    map<string,vector<int>> teacherDay, sectionDay;
    for(int c : tasks){
        const auto& course=courses[c];
        if(!teacherDay.count(course.teacher)) teacherDay[course.teacher]=vector<int>(D,0);
        if(!sectionDay.count(course.section)) sectionDay[course.section]=vector<int>(D,0);
        int bestSlot=-1,bestRoom=-1;
        tuple<int,int,int,int,int,int> best={INT_MAX,INT_MAX,INT_MAX,INT_MAX,INT_MAX,INT_MAX};
        for(int s=0;s<S;s++){
            int day=s/P, period=s%P;
            for(int r=0;r<(int)rooms.size();r++){
                if(!fits(c,r,s,timetable)) continue;
                int adjacent=0;
                for(const auto& x:timetable){
                    if(courses[x.course].section==course.section && x.slot/P==day && abs(x.slot%P-period)==1) adjacent++;
                }
                // First spread teacher and section load, then avoid consecutive sessions.
                auto rank=make_tuple(teacherDay[course.teacher][day],sectionDay[course.section][day],
                    adjacent,slotLoad[s],rooms[r].capacity-course.students,s);
                if(rank<best){best=rank;bestSlot=s;bestRoom=r;}
            }
        }
        if(bestSlot>=0){
            timetable.push_back({c,bestRoom,bestSlot});
            teacherDay[course.teacher][bestSlot/P]++;
            sectionDay[course.section][bestSlot/P]++;
            slotLoad[bestSlot]++;
        }
    }
}

bool dfs(const vector<int>& o,int i,vector<Assignment>& a,long long& nodes){
    if(++nodes>250000)return false;
    if(i==(int)o.size())return true;
    int c=o[i],start=0;
    for(auto x:a)if(x.course==c)start=max(start,x.slot+1);
    for(int s=start;s<TOTAL_SLOTS;++s)for(int r=0;r<(int)rooms.size();++r)if(fits(c,r,s,a)){
        a.push_back({
            c,r,s
        }
        );
        if(dfs(o,i+1,a,nodes))return true;
        a.pop_back();
        if(nodes>250000)return false;
    }
    return false;
}
void backtracking(){
    auto o=order();
    vector<Assignment> a;
    long long nodes=0;
    if(dfs(o,0,a,nodes))timetable=move(a);
    else timetable.clear();
}

// ==================================================================
// 05  JSON SERIALIZATION AND CSV EXPORT
// ==================================================================
string escapeJSON(const string& s){
    string out;
    for(char c:s){
        if(c=='"'||c=='\\'){
            out+='\\';
            out+=c;
        }else if(c=='\n')out+="\\n";
        else if(c=='\r')out+="\\r";
        else if(c=='\t')out+="\\t";
        else out+=c;
    }
    return out;
}
string jstr(const string& s){
    return "\""+escapeJSON(s)+"\"";
}
string stateJSON(){
    ostringstream o;
    o<<"{\"courses\":"<<courses.size()<<",\"rooms\":"<<rooms.size()<<",\"expected\":"<<order().size()<<",\"scheduled\":"<<timetable.size()<<",\"valid\":"<<(validate()?"true":"false")<<",\"assignments\":[";
    auto a=timetable;
    sort(a.begin(),a.end(),[](auto x,auto y){
        return x.slot<y.slot;
    }
    );
    for(size_t i=0;i<a.size();++i){
        auto x=a[i];
        auto c=courses[x.course];
        if(i)o<<",";
        o<<"{\"day\":"<<jstr(days[x.slot/PERIODS_PER_DAY])<<",\"time\":"<<jstr(times[x.slot%PERIODS_PER_DAY])<<",\"course\":"<<jstr(c.name)<<",\"teacher\":"<<jstr(c.teacher)<<",\"section\":"<<jstr(c.section)<<",\"room\":"<<jstr(rooms[x.room].name)<<",\"students\":"<<c.students<<"}";
    }
    o<<"]}";
    return o.str();
}
string csvQuote(const string& s){
    if(s.find_first_of(",\"\r\n")==string::npos)return s;
    string r="\"";
    for(char c:s){
        if(c=='"')r+='"';
        r+=c;
    }
    return r+'"';
}
string exportCSV(){
    ostringstream o;
    o<<"day,time,course,teacher,section,room,students\r\n";
    for(auto x:timetable){
        auto c=courses[x.course];
        o<<days[x.slot/PERIODS_PER_DAY]<<","<<times[x.slot%PERIODS_PER_DAY]<<","<<csvQuote(c.name)<<","<<csvQuote(c.teacher)<<","<<csvQuote(c.section)<<","<<csvQuote(rooms[x.room].name)<<","<<c.students<<"\r\n";
    }
    return o.str();
}

// ==================================================================
// 06  PLATFORM-INDEPENDENT SOCKET UTILITIES
// ==================================================================
void closeSocket(Socket s){
#ifdef _WIN32
    closesocket(s);
#else
    close(s);
#endif
}

// ==================================================================
// 07  WEB SERVER AND HTTP API
// ==================================================================
string loadDashboard(){
    ifstream f("dashboard.html",ios::binary);
    if(!f)throw runtime_error("dashboard.html not found in working folder");
    return string((istreambuf_iterator<char>(f)),istreambuf_iterator<char>());
}
void respond(Socket s,int status,const string& type,const string& body,const string& extra=""){
    string h="HTTP/1.1 "+to_string(status)+(status==200?" OK":" Error")+"\r\nContent-Type: "+type+"\r\nContent-Length: "+to_string(body.size())+"\r\nConnection: close\r\nCache-Control: no-store\r\nAccess-Control-Allow-Origin: http://127.0.0.1:8765\r\n"+extra+"\r\n";
    string response=h+body;
    size_t sent=0;
    while(sent<response.size()){
        int n=send(s,response.data()+sent,(int)min((size_t)16384,response.size()-sent),0);
        if(n<=0)break;
        sent+=n;
    }
}
void handle(Socket client){
    try{
        string request;
        char buf[8192];
        size_t headerEnd=string::npos;
        while((headerEnd=request.find("\r\n\r\n"))==string::npos){
            int n=recv(client,buf,sizeof(buf),0);
            if(n<=0)return;
            request.append(buf,n);
            if(request.size()>1024*1024)throw runtime_error("Headers too large");
        }
        string header=request.substr(0,headerEnd),body=request.substr(headerEnd+4);
        istringstream head(header);
        string method,path,version;
        head>>method>>path>>version;
        size_t length=0;
        string line;
        while(getline(head,line)){
            auto colon=line.find(':');
            if(colon==string::npos)continue;
            string key=trim(line.substr(0,colon));
            transform(key.begin(),key.end(),key.begin(),[](unsigned char c){
                return (char)tolower(c);
            }
            );
            if(key=="content-length")length=stoul(trim(line.substr(colon+1)));
        }
        if(length>1024*1024)throw runtime_error("CSV upload exceeds 1 MB");
        while(body.size()<length){
            int n=recv(client,buf,(int)min(sizeof(buf),length-body.size()),0);
            if(n<=0)throw runtime_error("Upload interrupted");
            body.append(buf,n);
        }
        if(path=="/"||path=="/dashboard.html")respond(client,200,"text/html; charset=utf-8",loadDashboard());
        else if(path=="/api/data")respond(client,200,"application/json",stateJSON());
        else if(path=="/api/courses"&&method=="POST"){
            importCourses(body);
            respond(client,200,"application/json",stateJSON());
        }else if(path=="/api/rooms"&&method=="POST"){
            importRooms(body);
            respond(client,200,"application/json",stateJSON());
        }else if(path=="/api/generate"&&method=="POST"){
            auto begin=chrono::steady_clock::now();
            if(trim(body)=="backtracking")backtracking();
            else if(trim(body)=="greedy")greedy();
            else throw runtime_error("Unknown algorithm");
            double ms=chrono::duration<double,milli>(chrono::steady_clock::now()-begin).count();
            ostringstream o;
            o<<"{\"elapsed_ms\":"<<ms<<",\"result\":"<<stateJSON()<<"}";
            respond(client,200,"application/json",o.str());
        }else if(path=="/api/export")respond(client,200,"text/csv; charset=utf-8",exportCSV(),"Content-Disposition: attachment; filename=smart_campus_timetable.csv\r\n");
        else respond(client,404,"application/json","{\"error\":\"Not found\"}");
    }catch(const exception& e){
        respond(client,400,"application/json","{\"error\":"+jstr(e.what())+"}");
    }
}

// ==================================================================
// 08  APPLICATION ENTRY POINT
// ==================================================================
int main(int argc,char**argv){
    try{
        sample();
        if(argc>1&&string(argv[1])=="--self-test"){
            greedy();
            if(!validate())return 2;
            backtracking();
            if(!validate())return 3;
            cout<<"PASS: "<<timetable.size()<<" sessions, no clashes\n";
            return 0;
        }
#ifdef _WIN32
        WSADATA wsa;
        if(WSAStartup(MAKEWORD(2,2),&wsa)!=0)throw runtime_error("Winsock initialization failed");
#endif
        Socket server=socket(AF_INET,SOCK_STREAM,0);
        if(server==INVALID_SOCKET)throw runtime_error("Cannot create socket");
        int yes=1;
        setsockopt(server,SOL_SOCKET,SO_REUSEADDR,(const char*)&yes,sizeof(yes));
        sockaddr_in addr{
        };
        addr.sin_family=AF_INET;
        addr.sin_port=htons(8765);
        addr.sin_addr.s_addr=htonl(INADDR_LOOPBACK);
        if(bind(server,(sockaddr*)&addr,sizeof(addr))==SOCKET_ERROR)throw runtime_error("Port 8765 busy; close older server");
        if(listen(server,10)==SOCKET_ERROR)throw runtime_error("Cannot listen");
        cout<<"CampusFlow running: http://127.0.0.1:8765/dashboard.html\nKeep this terminal open. Press Ctrl+C to stop.\n";
        while(true){
            Socket client=accept(server,nullptr,nullptr);
            if(client==INVALID_SOCKET)continue;
            handle(client);
            closeSocket(client);
        }
    }catch(const exception& e){
        cerr<<"ERROR: "<<e.what()<<"\n";
        return 1;
    }
}
