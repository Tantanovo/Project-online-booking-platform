#include"cli.h"


void socket_client::print_info(){
    if(dl_flg){
        cout<<"--已登陆-------用户名："<<username<<"-------"<<endl;
        cout<<"1:查看预约   2:预订  3: 查看我的预约  4:取消预约  5:退出"<<endl;
        cout<<"-------------------------------------------------"<<endl;
        cout<<"请输入选项编号："<<endl;
        cin>>user_op;
        user_op+=offset;
    }
    else{
        cout<<"---未登陆-----游客-----"<<endl;
        cout<<"1:登陆   2:注册  3: 退出 "<<endl;
        cout<<"-----------------"<<endl;
        cout<<"请输入选项编号："<<endl;
        cin>>user_op;
        if(user_op==3)user_op=TC;
    }
}


void socket_client::user_register(){
    cout<<"请输入用户手机号码："<<endl;
    cin>>usertel;
    cout<<"请输入用户名"<<endl;
    cin>>username;
    string passwd,tmp;
    cout<<"请输入密码:"<<endl;
    cin>>passwd;
    cout<<"请再次输入密码"<<endl;
    cin>>tmp;
    if(usertel.empty()||username.empty()){
        cout<<"手机或用户名不能为空"<<endl;
        return;
    }
    if(passwd.compare(tmp)!=0){
        cout<<"密码不一致"<<endl;
        return;
    }
    Json::Value val;
    val["type"]=ZC;
    val["user_tel"]=usertel;
    val["user_name"]=username;
    val["user_passwd"]=passwd;
    send(sockfd,val.toStyledString().c_str(),strlen(val.toStyledString().c_str()),0);
    
    char buff[256]={0};
    if(recv(sockfd,buff,255,0)<=0){
        cout<<"ser close"<<endl;
        return;
    }
    val.clear();
    Json::Reader Read;
    if(!Read.parse(buff,val)){
        cout<<"json 解析失败"<<endl;
        return;
    }

    string s=val["status"].asString();
    if(s.compare("OK")!=0){
        cout<<"注册失败"<<endl;
        return;
    }

    dl_flg=true;
    cout<<"注册成功"<<endl;
    return;
}


void socket_client::user_login(){
    string tel,passwd;
    cout<<"请输入手机号码"<<endl;
    cin>>tel;
    cout<<"请输入密码"<<endl;
    cin>>passwd;

    if(tel.empty()||passwd.empty()){
        cout<<"帐号或密码不能为空"<<endl;
        return;
    }
    Json::Value val;
    val["type"]=DL;
    val["user_tel"]=tel;
    val["user_passwd"]=passwd;

    send(sockfd,val.toStyledString().c_str(),strlen(val.toStyledString().c_str()),0);

    char buff[256]={0};
    int n=recv(sockfd,buff,255,0);
    if(n<=0){
        cout<<"ser close"<<endl;
        return;
    }
    val.clear();
    Json::Reader read;
    if(!read.parse(buff,val)){
        cout<<"解析json失败"<<endl;
        return;
    }
    string st=val["status"].asString();
    if(st.compare("OK")!=0){
        cout<<"登陆失败"<<endl;
        return;
    }
    dl_flg=true;

    username=val["user_name"].asString();
    usertel=tel;

    cout<<"登陆成功"<<endl;
    return;

}


void socket_client::user_show_ticket(){
    Json::Value val;
    val["type"]=CKYY;
    send(sockfd,val.toStyledString().c_str(),strlen(val.toStyledString().c_str()),0);
    char buff[4096]={0};
    int n=recv(sockfd,buff,4095,0);
    //cout<<buff<<endl;
    if(n<=0){
        cout<<"ser close"<<endl;
        return;
    }

    m_val.clear();
    Json::Reader Read;
    if(!Read.parse(buff,m_val)){
        cout<<"json解析失败"<<endl;
        return;
    }

    string st=m_val["status"].asString();
    if(st.compare("OK")!=0){
        cout<<"查询预约信息失败"<<endl;
        return;
    }

    int num=m_val["num"].asInt();
    if(num==0){
        cout<<"没有可预约的信息"<<endl;
        return;
    }

    cout<<"编号  地点名称  总票数 已预订 时间"<<endl; 
    
    for(int i=0;i<num;i++){
        cout<<"-----------------------------------------------"<<endl;
        cout<<"|"<<m_val["arr"][i]["tk_id"].asString()<<"    ";
        cout<<m_val["arr"][i]["add"].asString()<<"    ";
        cout<<m_val["arr"][i]["max"].asString()<<"    ";
        cout<<m_val["arr"][i]["num"].asString()<<"    ";
        cout<<m_val["arr"][i]["use_date"].asString()<<"|"<<endl;
        cout<<"-----------------------------------------------"<<endl;
    }
    cout<<endl;
}



void socket_client::user_subscribe_ticket(){
    user_show_ticket();
    cout<<"请输入要预订的编号："<<endl;
    int index=0;
    cin>>index;
    //index  有效性检查
    Json::Value val;
    val["type"]=YD;
    val["tel"]=usertel;
    val["index"]=index;

    send(sockfd,val.toStyledString().c_str(),strlen(val.toStyledString().c_str()),0);

    char buff[256]={0};
    int n=recv(sockfd,buff,255,0);
    if(n<=0){
        cout<<"ser close"<<endl;
        return;
    }
    val.clear();
    Json::Reader read;
    if(!read.parse(buff,val)){
        cout<<"json 解析失败"<<endl;
        return;
    }
    string st=val["status"].asString();
    if(st.compare("OK")!=0){
        cout<<"预订失败"<<endl;
        return;
    }
    cout<<"预订成功"<<endl;
    return;
}


//取消一个我的预约
void socket_client::user_cancel_sub_ticket(){
    user_show_sub_ticket();
    cout << "请输入要取消的预约ID:" << endl;
    int yd_id = 0;
    cin >> yd_id;

    //  构建请求JSON
    Json::Value val;
    val["type"] = QXYD;
    val["tel"] = usertel;
    val["yd_id"] = yd_id;

   
    send(sockfd, val.toStyledString().c_str(), strlen(val.toStyledString().c_str()), 0);
    char buff[256]={0};
    int n=recv(sockfd,buff,255,0);
    if(n<=0){
        cout<<"ser close"<<endl;
        return;
    }
    val.clear();
    Json::Reader read;
    if(!read.parse(buff,val)){
        cout<<"json 解析失败"<<endl;
        return;
    }
    //待处理失败
    string status = val["status"].asString();
    if (status == "OK") {
        cout << "预约取消成功！" << endl;
    } else {
        // 失败时显示“输入错误”（包含yd_id不存在、无权限等情况）
        cout << "输入错误:该预约ID不存在或您无权取消" << endl;
    }
    return;
    
}


//显示我的预约
void socket_client::user_show_sub_ticket(){
    Json::Value val;
    val["type"] = CKYD;  
    val["tel"] = usertel; 
    
    send(sockfd, val.toStyledString().c_str(), strlen(val.toStyledString().c_str()), 0);

    // 接收服务器响应
    char buff[4096] = {0};
    int n = recv(sockfd, buff, 4095, 0);
    if (n <= 0) {
        cout << "服务器已断开连接" << endl;
        return;
    }

    
    m_val.clear();
    Json::Reader Read;
    if (!Read.parse(buff, m_val)) {
        cout << "json解析失败" << endl;
        return;
    }

    // 检查查询状态
    string st = m_val["status"].asString();
    if (st.compare("OK") != 0) {
        cout << "查询我的预约失败" << endl;
        return;
    }

    // 显示结果
    int num = m_val["num"].asInt();
    if (num == 0) {
        cout << "您暂无预约记录" << endl;
        return;
    }

    cout << "我的预约记录：" << endl;
    cout << "预约ID  项目编号  地点      可使用日期  预约时间" << endl;
    for (int i = 0; i < num; i++) {
        cout << "-------------------------------------------------------------------" << endl;
        cout << "|" << m_val["arr"][i]["yd_id"].asString() << "       ";    // 预约记录ID（sub_ticket.yd_id）
        cout << m_val["arr"][i]["tk_id"].asString() << "    ";         // 项目编号（ticket_info.tk_id）
        cout << m_val["arr"][i]["addr"].asString() << "    ";          // 预约地点（ticket_info.addr）
        cout << m_val["arr"][i]["use_date"].asString() << "    ";      // 可使用日期（ticket_info.use_date）
        cout << m_val["arr"][i]["curr_time"].asString() << "|" << endl;// 预约时间（sub_ticket.curr_time）
        cout << "-------------------------------------------------------------------" << endl;
    }
    cout << endl;
}


void socket_client::run(){
    while(runing){
        print_info();
        switch(user_op){
                case DL:
                user_login();
                break;
                case ZC:
                user_register();
                break;
                case CKYY://查看预约
                user_show_ticket();
                break;
                case YD://预订
                user_subscribe_ticket();
                break;
                case QXYD://取消预订
                user_cancel_sub_ticket();
                break;
                case CKYD://查看预订
                user_show_sub_ticket();
                break;
                case TC://退出
                runing=false;
                break;
            default:
            cout<<"输入无效"<<endl;
            break;
        }
    }
}


int main(){
    socket_client cli;
    if(!cli.connect_server())exit(1);
    cli.run();

    exit(0);
}