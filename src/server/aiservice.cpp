#include "server/aiservice.hpp"
#include <curl/curl.h>
#include <nlohmann/json.hpp>
#include <thread>
#include <stdexcept>
#include <sstream>

using json = nlohmann::json;

// 实现Pimpl模式的私有类
class AIService::Impl {
public:
    Impl() : api_key_(), api_url_(), error_handler_() {
        curl_global_init(CURL_GLOBAL_ALL);
    }

    ~Impl() {
        curl_global_cleanup();
    }

    bool init(const std::string& api_key, const std::string& api_url) {
        api_key_ = api_key;
        api_url_ = api_url;
        return true;
    }

    std::future<std::string> summarize_text(const std::string& text, int max_length) {
        return std::async(std::launch::async, &Impl::do_summarize, this, text, max_length);
    }

    void set_error_handler(std::function<void(int, const std::string&)> handler) {
        error_handler_ = handler;
    }

private:
    std::string api_key_;
    std::string api_url_;
    std::function<void(int, const std::string&)> error_handler_;

    // 静态回调函数用于CURL
    static size_t write_callback(void* contents, size_t size, size_t nmemb, std::string* s) {
        size_t newLength = size * nmemb;
        try {
            s->append((char*)contents, newLength);
        } catch (std::bad_alloc &e) {
            return 0;
        }
        return newLength;
    }

    std::string do_summarize(const std::string& text, int max_length) {
        if (api_key_.empty() || api_url_.empty()) {
            if (error_handler_) {
                error_handler_(1, "AI service not initialized");
            }
            return "";
        }

        CURL* curl = curl_easy_init();
        if (!curl) {
            if (error_handler_) {
                error_handler_(2, "Failed to initialize CURL");
            }
            return "";
        }

        // 构建请求数据
        json request_data;
        request_data["prompt"] = "Summarize the following text in no more than " + std::to_string(max_length) + " words: " + text;
        request_data["max_tokens"] = max_length * 2; // 预估每个词约2个token
        request_data["temperature"] = 0.7;

        std::string post_data = request_data.dump();
        struct curl_slist* headers = nullptr;
        headers = curl_slist_append(headers, "Content-Type: application/json");
        headers = curl_slist_append(headers, ("Authorization: Bearer " + api_key_).c_str());

        std::string response_string;
        CURLcode res;

        curl_easy_setopt(curl, CURLOPT_URL, api_url_.c_str());
        curl_easy_setopt(curl, CURLOPT_HTTPHEADER, headers);
        curl_easy_setopt(curl, CURLOPT_POSTFIELDS, post_data.c_str());
        curl_easy_setopt(curl, CURLOPT_WRITEFUNCTION, write_callback);
        curl_easy_setopt(curl, CURLOPT_WRITEDATA, &response_string);

        res = curl_easy_perform(curl);
        long http_code = 0;
        curl_easy_getinfo(curl, CURLINFO_RESPONSE_CODE, &http_code);

        curl_slist_free_all(headers);
        curl_easy_cleanup(curl);

        if (res != CURLE_OK) {
            if (error_handler_) {
                error_handler_(3, "CURL error: " + std::string(curl_easy_strerror(res)));
            }
            return "";
        }

        if (http_code != 200) {
            if (error_handler_) {
                error_handler_(4, "API request failed with HTTP code: " + std::to_string(http_code) + ", response: " + response_string);
            }
            return "";
        }

        try {
            json response_json = json::parse(response_string);
            if (response_json.contains("choices") && !response_json["choices"].empty()) {
                return response_json["choices"][0]["text"].get<std::string>();
            } else {
                if (error_handler_) {
                    error_handler_(5, "Invalid API response format");
                }
                return "";
            }
        } catch (json::parse_error& e) {
            if (error_handler_) {
                error_handler_(6, "Failed to parse API response: " + std::string(e.what()));
            }
            return "";
        }
    }
};

// AIService类的实现
AIService::AIService() : pimpl(std::make_unique<Impl>()) {}

AIService::~AIService() = default;

bool AIService::init(const std::string& api_key, const std::string& api_url) {
    return pimpl->init(api_key, api_url);
}

std::future<std::string> AIService::summarize_text(const std::string& text, int max_length) {
    return pimpl->summarize_text(text, max_length);
}

void AIService::set_error_handler(std::function<void(int, const std::string&)> handler) {
    pimpl->set_error_handler(handler);
}