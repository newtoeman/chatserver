#把指定路径下的所有源文件名字放入变量SRC_LIST...里
aux_source_directory(. SRC_LIST)
aux_source_directory(./db DB_LIST)
aux_source_directory(./model MODEL_LIST)
aux_source_directory(./redis REDIS_LIST)
#表示生成可执行文件server，由变量所定义的源文件编译而来
add_executable(ChatServer ${SRC_LIST} ${DB_LIST} ${MODEL_LIST} ${REDIS_LIST})
#表示需要链接下面的库文件
target_link_libraries(ChatServer muduo_net muduo_base mysqlclient hiredis pthread)