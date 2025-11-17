#include"ser.h"

//mysql_client

//socket_listen

//socket_con

void socket_con::send_err(){
    Json::Value res_val;
    res_val["status"]="ERR";
    send(c,res_val.toStyledString().c_str(),strlen(res_val.toStyledString().c_str()),0);
}

void socket_con::send_ok(){
    Json::Value res_val;
    res_val["status"]="OK";
    send(c,res_val.toStyledString().c_str(),strlen(res_val.toStyledString().c_str()),0);
}

void socket_con::user_register(){
    string tel,passwd,username;
    tel=val["user_tel"].asString();
    passwd=val["user_passwd"].asString();
    username=val["user_name"].asString();

    if(tel.empty()||passwd.empty()||username.empty()){
        send_err();
        return;
    }

    mysql_client cli;
    if(!cli.mysql_connectserver()){
        send_err();
        return;
    }

    if(!cli.mysql_register(tel,passwd,username)){
        send_err();
        return;
    }
    send_ok();
    return;

}

void socket_con::user_login(){
    string tel=val["user_tel"].asString();
    string passwd=val["user_passwd"].asString();
    string user_name;

    mysql_client cli;
    if(!cli.mysql_connectserver()){
        send_err();
        return;
    }
    if(!cli.mysql_login(tel,passwd,user_name)){
        send_err();
        return;
    }

    Json::Value res_val;
    res_val["status"]="OK";
    res_val["user_name"]=user_name;
    send(c,res_val.toStyledString().c_str(),strlen(res_val.toStyledString().c_str()),0);
    return;

}

void socket_con::user_show_ticket(){
    Json::Value resval;
    mysql_client cli;
    if(!cli.mysql_connectserver()){
        send_err();
        return;
    }
    if(!cli.mysql_show_ticket(resval)){
        send_err();
        return;
    }

    send(c,resval.toStyledString().c_str(),strlen(resval.toStyledString().c_str()),0);
    return;
}

void socket_con::user_subscribe_ticket(){
    //client  ->  tk_id ,tel
    int tk_id=val["index"].asInt();
    string tel=val["tel"].asString();

    mysql_client cli;
    if(!cli.mysql_connectserver()){
        cout<<"connect mysql err"<<endl;
        send_err();
        return;
    }
    if(!cli.mysql_subscribe_ticket(tk_id,tel)){
        send_err();
        return;
    }
    send_ok();
    return;
}

void socket_con::user_cancel_sub_ticket(){
    string tel = val["tel"].asString();
    int yd_id = val["yd_id"].asInt();

    Json::Value resval;  // 存储要返回给客户端的结果
    mysql_client cli;    // 数据库操作实例
    if (!cli.mysql_connectserver()) {
        send_err();
        return;
    }
    if (!cli.mysql_cancel_sub_ticket(yd_id,tel)) {
        send_err();
        return;
    }
    resval["status"] = "OK";  
    send(c, resval.toStyledString().c_str(), strlen(resval.toStyledString().c_str()), 0);

}

void socket_con::user_show_sub_ticket(){
    string tel = val["tel"].asString();

    Json::Value resval;  // 存储要返回给客户端的结果
    mysql_client cli;    // 数据库操作实例
    if (!cli.mysql_connectserver()) {
        send_err();
        return;
    }
    if (!cli.mysql_show_sub_ticket(tel, resval)) {
        send_err();
        return;
    }
    send(c, resval.toStyledString().c_str(), strlen(resval.toStyledString().c_str()), 0);
}


void socket_con::recv_data(){
    char buff[256]={0};
    int n=recv(c,buff,255,0);
    if(n<=0){
        cout<<"client close"<<endl;
        delete this;
        return;
    }

    //测试
    cout<<"recv:"<<buff<<endl;

    Json::Reader Read;
    if(!Read.parse(buff,val)){
        cout<<"recv_data:解析json失败"<<endl;
        send_err();
        return;
    }
    int ops=val["type"].asInt();
    switch(ops){
                case DL://登陆
                user_login();
                break;
                case ZC://注册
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
                break;
            default:
            cout<<"输入无效"<<endl;
            break;
    }
    //解析
   
}


//callback
void SOCK_CON_CALLBACK(int fd,short ev,void *arg){
    socket_con*q=(socket_con*)arg;
    if(ev&EV_READ){
        q->recv_data();
    }
}

void SOCK_LIS_CALLBACK(int sockfd,short ev,void *arg){
    socket_listen* p=(socket_listen*)arg;
    if(p==NULL)return;
    
    if(ev&EV_READ){ //处理读事件
        int c=p->accept_client();
        if(c==-1)return;
        cout<<"accept:c="<<c<<endl;

        socket_con *q=new socket_con(c);
        struct event*c_ev=event_new(p->get_base(),c,EV_READ|EV_PERSIST,SOCK_CON_CALLBACK,q);
        if(c_ev==NULL){
            close(c);
            delete q;
            return;
        }
        q->set_ev(c_ev);
        //添加到libevent
        event_add(c_ev,NULL);
    }

}

int main(){
    //监听套接字
    socket_listen socket_ser;
    if(!socket_ser.socket_init()){
        cout<<"socket init err!"<<endl;
        exit(1);
    }
    //创建libevent base
    struct event_base*base=event_init();
    if(base==NULL){
        cout<<"base null"<<endl;
        exit(1);
    }

    //设置socket_listen中的libevent中的base
    socket_ser.set_base(base);

    //添加sockfd到libevent
    struct event*sock_ev=event_new(base,socket_ser.getsockfd(),EV_READ|EV_PERSIST,SOCK_LIS_CALLBACK,&socket_ser);
    event_add(sock_ev,NULL);
    //启动事件循环
    event_base_dispatch(base);//select poll epoll
    //释放资源
    event_free(sock_ev);
    event_base_free(base);


    return 0;
}