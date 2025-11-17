#include<iostream>
#include<stdlib.h>
#include<string.h>
#include<unistd.h>
#include<string>
#include<netinet/in.h>
#include<sys/socket.h>
#include<arpa/inet.h>
#include<event.h>
#include<jsoncpp/json/json.h>
#include<mysql/mysql.h>

using namespace std;

const int listenmax=10;

enum op_type{
    DL=1,
    ZC,
    CKYY,
    YD,
    CKYD,
    QXYD,
    TC
};

//mysql数据库操作类
class mysql_client{
public:
    // 默认构造函数：初始化数据库连接参数（本地数据库默认配置）
    mysql_client(){
        db_ips="127.0.0.1";
        db_username="root";
        db_dbname="project_db";
        db_passwd="770202";
    }
    // 析构函数：关闭数据库连接
    ~mysql_client(){
        mysql_close(&mysql_con);
    }

    bool mysql_connectserver();
    // 参数：tel（手机号）、passwd（密码）、name（用户名）
    bool mysql_register(const string &tel,const string &passwd,const string &name);
    bool mysql_login(const string&tel,const string &passwd,string &name);
    // 查看可预约信息：从数据库查询预约数据，存入JSON对象
    // 参数：resval（输出参数，存储查询结果）
    bool mysql_show_ticket(Json::Value&resval);
    bool mysql_subscribe_ticket(int tk_id,string tel);

    //查看我的预约，增加函数设计参数
    //取消预约，增加函数设计参数
    bool mysql_cancel_sub_ticket(int yd_id, const string& tel);
    bool mysql_show_sub_ticket(const string& tel, Json::Value& resval);

private:
    // 事务开始（用于需要原子性的操作，如预订时减库存+记录预订）
    bool mysql_user_begin();

    // 事务提交（操作成功时确认变更）
    bool mysql_user_commit();

    // 事务回滚（操作失败时撤销变更）
    bool mysql_user_rollback();
    
private:
    MYSQL mysql_con;
    string db_ips;
    string db_username;
    string db_dbname;
    string db_passwd;
};



//服务器监听
class socket_listen{
public:
    socket_listen(){
        sockfd=-1;
        m_port=6000;
        m_ips="127.0.0.1";
    }
    socket_listen(string ips,short port):m_ips(ips),m_port(port){
        sockfd=-1;
    }

    bool socket_init();
    int accept_client();

    void set_base(struct event_base*base){
        this->base=base;
    }
    int getsockfd()const{
        return sockfd;
    }
    struct event_base* get_base()const{
        return base;
    }

private:
    int sockfd;
    short m_port;
    string m_ips;
    struct event_base * base;
};


//客户端连接处理
class socket_con{
public:
    socket_con(int fd):c(fd){
        c_ev=NULL;
    }
    void set_ev(struct event*ev){
        c_ev=ev;
    }
    ~socket_con(){
        event_free(c_ev);
        close(c);
    }
    void recv_data();
    void send_err();
    void send_ok();
    void user_register();
    void user_login();
    void user_show_ticket();//查看预约信息
    void user_subscribe_ticket();//预订
    void user_cancel_sub_ticket();
    void user_show_sub_ticket();
    

   
private:
    int c;
    struct event* c_ev;

    Json::Value val;
    //mysql_client cli;
};
