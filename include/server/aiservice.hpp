#ifndef AISERVICE_H
#define AISERVICE_H

#include <string>
#include <functional>
#include <memory>
#include <future>

class AIService {
public:
    AIService();
    ~AIService();

    // 初始化AI服务，加载配置
    bool init(const std::string& api_key, const std::string& api_url);

    // 异步总结文本
    std::future<std::string> summarize_text(const std::string& text, int max_length = 100);

    // 设置错误回调函数
    void set_error_handler(std::function<void(int, const std::string&)> handler);

private:
    class Impl;
    std::unique_ptr<Impl> pimpl; // Pimpl模式隐藏实现细节
};

#endif // AISERVICE_H