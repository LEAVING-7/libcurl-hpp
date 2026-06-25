#define DOCTEST_CONFIG_IMPLEMENT_WITH_MAIN
#include <string>

#include <doctest/doctest.h>

#include <curl/curl.hpp>

namespace {
size_t WriteCallback(char *ptr, size_t size, size_t nmemb, void *userdata) {
  auto *response = static_cast<std::string *>(userdata);
  const size_t total = size * nmemb;
  response->append(ptr, total);
  return total;
}

struct CurlGlobal {
  CurlGlobal() {
    const CURLcode code = curl_global_init(CURL_GLOBAL_DEFAULT);
    REQUIRE(code == CURLE_OK);
  }

  ~CurlGlobal() { curl_global_cleanup(); }
};

}  // namespace

TEST_CASE("Easy::create returns a valid handle") {
  const CurlGlobal global;
  curl::Easy easy = curl::Easy::create();
  CHECK(easy);
}

TEST_CASE("Slist::append extends the header list") {
  const CurlGlobal global;
  curl::Slist list;
  CHECK(list.append("Accept: */*"));
  CHECK(list.append("User-Agent: curl-hpp-test"));
}

TEST_CASE("Url round-trips host and path") {
  const CurlGlobal global;
  curl::Url url = curl::Url::create();
  REQUIRE(url);

  const char *input = "https://example.com/path";
  REQUIRE(url.set(CURLUPART_URL, input, 0) == CURLUE_OK);

  char *output = nullptr;
  REQUIRE(url.get(CURLUPART_URL, &output, 0) == CURLUE_OK);
  REQUIRE(output != nullptr);
  CHECK(std::string(output) == input);
  curl_free(output);
}

TEST_CASE("setopt enforces CURLOPT_URL type at compile time") {
  const CurlGlobal global;
  curl::Easy easy = curl::Easy::create();
  REQUIRE(easy);
  CHECK(easy.setopt<CURLOPT_URL>("https://example.com") == CURLE_OK);
}

TEST_CASE("HTTP GET https://example.com") {
  const CurlGlobal global;
  curl::Easy easy = curl::Easy::create();
  REQUIRE(easy);

  std::string response;
  REQUIRE(easy.setopt<CURLOPT_URL>("https://example.com") == CURLE_OK);
  REQUIRE(easy.setopt<CURLOPT_WRITEFUNCTION>(WriteCallback) == CURLE_OK);
  REQUIRE(easy.setopt<CURLOPT_WRITEDATA>(&response) == CURLE_OK);
  REQUIRE(easy.setopt<CURLOPT_FOLLOWLOCATION>(1L) == CURLE_OK);

  const CURLcode code = easy.perform();
  INFO("curl error: " << curl::Easy::strerror(code));
  REQUIRE(code == CURLE_OK);
  CHECK(response.find("Example Domain") != std::string::npos);

  long http_code = 0;
  REQUIRE(easy.getinfo<CURLINFO_RESPONSE_CODE>(&http_code) == CURLE_OK);
  CHECK(http_code == 200);
}
