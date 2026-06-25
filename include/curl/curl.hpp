#pragma once

#include <type_traits>
#include <utility>
#include <vector>

#include <curl/curl.h>

namespace curl {
namespace detail {
template <typename T, auto deleter>
class CurlPtr {
 public:
  using pointer = T *;
  using element_type = T;
  using deleter_type = decltype(deleter);

  static_assert(std::is_pointer_v<pointer>, "CurlPtr<T, deleter> requires T* to be a valid type.");
  static_assert(std::is_invocable_v<deleter_type, pointer>,
                "CurlPtr<T, deleter> requires deleter(T*) to be callable.");

  constexpr CurlPtr() noexcept : ptr_(nullptr) {}

  constexpr CurlPtr(std::nullptr_t) noexcept : ptr_(nullptr) {}

  explicit constexpr CurlPtr(pointer ptr) noexcept : ptr_(ptr) {}

  CurlPtr(const CurlPtr &) = delete;
  CurlPtr &operator=(const CurlPtr &) = delete;

  CurlPtr(CurlPtr &&other) noexcept : ptr_(other.release()) {}

  CurlPtr &operator=(CurlPtr &&other) noexcept {
    if (this != &other) {
      reset(other.release());
    }
    return *this;
  }

  CurlPtr &operator=(std::nullptr_t) noexcept {
    reset();
    return *this;
  }

  ~CurlPtr() noexcept {
    if (ptr_ != nullptr) {
      deleter(ptr_);
    }
  }

  [[nodiscard]]
  constexpr deleter_type get_deleter() const noexcept {
    return deleter;
  }

  [[nodiscard]]
  pointer raw_ptr() const noexcept {
    return ptr_;
  }

  explicit operator bool() const noexcept { return ptr_ != nullptr; }

  [[nodiscard]]
  pointer release() noexcept {
    return std::exchange(ptr_, nullptr);
  }

  void reset(pointer ptr = nullptr) noexcept {
    pointer old = std::exchange(ptr_, ptr);
    if (old != nullptr) {
      deleter(old);
    }
  }

  void swap(CurlPtr &other) noexcept { std::swap(ptr_, other.ptr_); }

  friend void swap(CurlPtr &lhs, CurlPtr &rhs) noexcept { lhs.swap(rhs); }

 protected:
  T *ptr_;
};

// Option/info type predicates — logic mirrors curl/typecheck-gcc.h (C++ constexpr form).
template <typename T>
constexpr bool curlcheck_long_option(T option) {
  return (T(0) < option) && (option < CURLOPTTYPE_OBJECTPOINT);
}

template <typename T>
constexpr bool curlcheck_off_t_option(T option) {
  return (option > CURLOPTTYPE_OFF_T) && (option < CURLOPTTYPE_BLOB);
}

constexpr bool curlcheck_curl_option(CURLoption option) {
  return (option == CURLOPT_STREAM_DEPENDS) || (option == CURLOPT_STREAM_DEPENDS_E);
}

constexpr bool curlcheck_string_option(CURLoption option) {
  return (option == CURLOPT_ABSTRACT_UNIX_SOCKET) || (option == CURLOPT_ACCEPT_ENCODING)
         || (option == CURLOPT_ALTSVC) || (option == CURLOPT_CAINFO) || (option == CURLOPT_CAPATH)
         || (option == CURLOPT_COOKIE) || (option == CURLOPT_COOKIEFILE)
         || (option == CURLOPT_COOKIEJAR) || (option == CURLOPT_COOKIELIST)
         || (option == CURLOPT_CRLFILE) || (option == CURLOPT_CUSTOMREQUEST)
         || (option == CURLOPT_DEFAULT_PROTOCOL) || (option == CURLOPT_DNS_INTERFACE)
         || (option == CURLOPT_DNS_LOCAL_IP4) || (option == CURLOPT_DNS_LOCAL_IP6)
         || (option == CURLOPT_DNS_SERVERS) || (option == CURLOPT_DOH_URL)
         || (option == CURLOPT_ECH) || (option == CURLOPT_EGDSOCKET)
         || (option == CURLOPT_FTP_ACCOUNT) || (option == CURLOPT_FTP_ALTERNATIVE_TO_USER)
         || (option == CURLOPT_FTPPORT) || (option == CURLOPT_HAPROXY_CLIENT_IP)
         || (option == CURLOPT_HSTS) || (option == CURLOPT_INTERFACE)
         || (option == CURLOPT_ISSUERCERT) || (option == CURLOPT_KEYPASSWD)
         || (option == CURLOPT_KRBLEVEL) || (option == CURLOPT_LOGIN_OPTIONS)
         || (option == CURLOPT_MAIL_AUTH) || (option == CURLOPT_MAIL_FROM)
         || (option == CURLOPT_NETRC_FILE) || (option == CURLOPT_NOPROXY)
         || (option == CURLOPT_PASSWORD) || (option == CURLOPT_PINNEDPUBLICKEY)
         || (option == CURLOPT_PRE_PROXY) || (option == CURLOPT_PROTOCOLS_STR)
         || (option == CURLOPT_PROXY) || (option == CURLOPT_PROXY_CAINFO)
         || (option == CURLOPT_PROXY_CAPATH) || (option == CURLOPT_PROXY_CRLFILE)
         || (option == CURLOPT_PROXY_ISSUERCERT) || (option == CURLOPT_PROXY_KEYPASSWD)
         || (option == CURLOPT_PROXY_PINNEDPUBLICKEY) || (option == CURLOPT_PROXY_SERVICE_NAME)
         || (option == CURLOPT_PROXY_SSL_CIPHER_LIST) || (option == CURLOPT_PROXY_SSLCERT)
         || (option == CURLOPT_PROXY_SSLCERTTYPE) || (option == CURLOPT_PROXY_SSLKEY)
         || (option == CURLOPT_PROXY_SSLKEYTYPE) || (option == CURLOPT_PROXY_TLS13_CIPHERS)
         || (option == CURLOPT_PROXY_TLSAUTH_PASSWORD) || (option == CURLOPT_PROXY_TLSAUTH_TYPE)
         || (option == CURLOPT_PROXY_TLSAUTH_USERNAME) || (option == CURLOPT_PROXYPASSWORD)
         || (option == CURLOPT_PROXYUSERNAME) || (option == CURLOPT_PROXYUSERPWD)
         || (option == CURLOPT_RANDOM_FILE) || (option == CURLOPT_RANGE)
         || (option == CURLOPT_REDIR_PROTOCOLS_STR) || (option == CURLOPT_REFERER)
         || (option == CURLOPT_REQUEST_TARGET) || (option == CURLOPT_RTSP_SESSION_ID)
         || (option == CURLOPT_RTSP_STREAM_URI) || (option == CURLOPT_RTSP_TRANSPORT)
         || (option == CURLOPT_SASL_AUTHZID) || (option == CURLOPT_SERVICE_NAME)
         || (option == CURLOPT_SOCKS5_GSSAPI_SERVICE) || (option == CURLOPT_SSH_HOST_PUBLIC_KEY_MD5)
         || (option == CURLOPT_SSH_HOST_PUBLIC_KEY_SHA256) || (option == CURLOPT_SSH_KNOWNHOSTS)
         || (option == CURLOPT_SSH_PRIVATE_KEYFILE) || (option == CURLOPT_SSH_PUBLIC_KEYFILE)
         || (option == CURLOPT_SSLCERT) || (option == CURLOPT_SSLCERTTYPE)
         || (option == CURLOPT_SSLENGINE) || (option == CURLOPT_SSLKEY)
         || (option == CURLOPT_SSLKEYTYPE) || (option == CURLOPT_SSL_CIPHER_LIST)
         || (option == CURLOPT_SSL_EC_CURVES) || (option == CURLOPT_SSL_SIGNATURE_ALGORITHMS)
         || (option == CURLOPT_TLS13_CIPHERS) || (option == CURLOPT_TLSAUTH_PASSWORD)
         || (option == CURLOPT_TLSAUTH_TYPE) || (option == CURLOPT_TLSAUTH_USERNAME)
         || (option == CURLOPT_UNIX_SOCKET_PATH) || (option == CURLOPT_URL)
         || (option == CURLOPT_USERAGENT) || (option == CURLOPT_USERNAME)
         || (option == CURLOPT_AWS_SIGV4) || (option == CURLOPT_USERPWD)
         || (option == CURLOPT_XOAUTH2_BEARER);
}

constexpr bool curlcheck_write_cb_option(CURLoption option) {
  return (option == CURLOPT_HEADERFUNCTION) || (option == CURLOPT_WRITEFUNCTION);
}

constexpr bool curlcheck_conv_cb_option(CURLoption option) {
  return (option == CURLOPT_CONV_TO_NETWORK_FUNCTION)
         || (option == CURLOPT_CONV_FROM_NETWORK_FUNCTION)
         || (option == CURLOPT_CONV_FROM_UTF8_FUNCTION);
}

constexpr bool curlcheck_cb_data_option(CURLoption option) {
  return (option == CURLOPT_CHUNK_DATA) || (option == CURLOPT_CLOSESOCKETDATA)
         || (option == CURLOPT_DEBUGDATA) || (option == CURLOPT_FNMATCH_DATA)
         || (option == CURLOPT_HEADERDATA) || (option == CURLOPT_HSTSREADDATA)
         || (option == CURLOPT_HSTSWRITEDATA) || (option == CURLOPT_INTERLEAVEDATA)
         || (option == CURLOPT_IOCTLDATA) || (option == CURLOPT_OPENSOCKETDATA)
         || (option == CURLOPT_PREREQDATA) || (option == CURLOPT_XFERINFODATA)
         || (option == CURLOPT_READDATA) || (option == CURLOPT_SEEKDATA)
         || (option == CURLOPT_SOCKOPTDATA) || (option == CURLOPT_SSH_KEYDATA)
         || (option == CURLOPT_SSL_CTX_DATA) || (option == CURLOPT_WRITEDATA)
         || (option == CURLOPT_RESOLVER_START_DATA) || (option == CURLOPT_TRAILERDATA)
         || (option == CURLOPT_SSH_HOSTKEYDATA);
}

constexpr bool curlcheck_postfields_option(CURLoption option) {
  return (option == CURLOPT_POSTFIELDS) || (option == CURLOPT_COPYPOSTFIELDS);
}

constexpr bool curlcheck_slist_option(CURLoption option) {
  return (option == CURLOPT_HTTP200ALIASES) || (option == CURLOPT_HTTPHEADER)
         || (option == CURLOPT_MAIL_RCPT) || (option == CURLOPT_POSTQUOTE)
         || (option == CURLOPT_PREQUOTE) || (option == CURLOPT_PROXYHEADER)
         || (option == CURLOPT_QUOTE) || (option == CURLOPT_RESOLVE)
         || (option == CURLOPT_TELNETOPTIONS) || (option == CURLOPT_CONNECT_TO);
}

constexpr bool curlcheck_multicb_data_option(CURLMoption option) {
  return (option == CURLMOPT_NOTIFYDATA) || (option == CURLMOPT_PUSHDATA)
         || (option == CURLMOPT_SOCKETDATA) || (option == CURLMOPT_TIMERDATA);
}

constexpr bool curlcheck_charpp_option(CURLMoption option) {
  return (option == CURLMOPT_PIPELINING_SERVER_BL) || (option == CURLMOPT_PIPELINING_SITE_BL);
}

constexpr bool curlcheck_string_info(CURLINFO info) {
  return (CURLINFO_STRING < info) && (info < CURLINFO_LONG) && (info != CURLINFO_PRIVATE);
}

constexpr bool curlcheck_long_info(CURLINFO info) {
  return (CURLINFO_LONG < info) && (info < CURLINFO_DOUBLE);
}

constexpr bool curlcheck_double_info(CURLINFO info) {
  return (CURLINFO_DOUBLE < info) && (info < CURLINFO_SLIST);
}

constexpr bool curlcheck_slist_info(CURLINFO info) {
  return (info == CURLINFO_SSL_ENGINES) || (info == CURLINFO_COOKIELIST);
}

constexpr bool curlcheck_tlssessioninfo_info(CURLINFO info) {
  return (info == CURLINFO_TLS_SSL_PTR) || (info == CURLINFO_TLS_SESSION);
}

constexpr bool curlcheck_certinfo_info(CURLINFO info) { return info == CURLINFO_CERTINFO; }

constexpr bool curlcheck_socket_info(CURLINFO info) {
  return (CURLINFO_SOCKET < info) && (info < CURLINFO_OFF_T);
}

constexpr bool curlcheck_off_t_info(CURLINFO info) { return CURLINFO_OFF_T < info; }

typedef size_t (*Wcurl_interleave_callback1)(void *p, size_t s, size_t n, void *u);
typedef size_t (*Wcurl_interleave_callback2)(char *p, size_t s, size_t n, void *u);

template <typename T>
constexpr bool is_any_ptr_v =
    std::is_same_v<std::remove_cv_t<std::remove_reference_t<T>>, std::nullptr_t>
    || std::is_pointer_v<std::remove_reference_t<T>>;

template <CURLoption option, typename T>
constexpr void check_curl_option() {
  if constexpr (curlcheck_long_option(option)) {
    static_assert(std::is_convertible_v<T, long>, "expected long");
  } else if constexpr (curlcheck_off_t_option(option)) {
    static_assert(std::is_convertible_v<T, curl_off_t>, "expected curl_off_t");
  } else if constexpr (curlcheck_string_option(option)) {
    static_assert(std::is_convertible_v<T, const char *>, "expected const char *");
  } else if constexpr (option == CURLOPT_PRIVATE) {
  } else if constexpr (curlcheck_write_cb_option(option)) {
    static_assert(std::is_convertible_v<T, curl_write_callback>, "expected curl_write_callback");
  } else if constexpr (curlcheck_curl_option(option)) {
    static_assert(std::is_convertible_v<T, CURL *>, "expected CURL *");
  } else if constexpr (option == CURLOPT_RESOLVER_START_FUNCTION) {
    static_assert(std::is_convertible_v<T, curl_resolver_start_callback>,
                  "expected curl_resolver_start_callback");
  } else if constexpr (option == CURLOPT_READFUNCTION) {
    static_assert(std::is_convertible_v<T, curl_read_callback>, "expected curl_read_callback");
  } else if constexpr (option == CURLOPT_IOCTLFUNCTION) {
    static_assert(std::is_convertible_v<T, curl_ioctl_callback>, "expected curl_ioctl_callback");
  } else if constexpr (option == CURLOPT_SOCKOPTFUNCTION) {
    static_assert(std::is_convertible_v<T, curl_sockopt_callback>,
                  "expected curl_sockopt_callback");
  } else if constexpr (option == CURLOPT_OPENSOCKETFUNCTION) {
    static_assert(std::is_convertible_v<T, curl_opensocket_callback>,
                  "expected curl_opensocket_callback");
  } else if constexpr (option == CURLOPT_PROGRESSFUNCTION) {
    static_assert(std::is_convertible_v<T, curl_progress_callback>,
                  "expected curl_progress_callback");
  } else if constexpr (option == CURLOPT_XFERINFOFUNCTION) {
    static_assert(std::is_convertible_v<T, curl_xferinfo_callback>,
                  "expected curl_xferinfo_callback");
  } else if constexpr (option == CURLOPT_DEBUGFUNCTION) {
    static_assert(std::is_convertible_v<T, curl_debug_callback>, "expected curl_debug_callback");
  } else if constexpr (option == CURLOPT_SSL_CTX_FUNCTION) {
    static_assert(std::is_convertible_v<T, curl_ssl_ctx_callback>,
                  "expected curl_ssl_ctx_callback");
  } else if constexpr (curlcheck_conv_cb_option(option)) {
    static_assert(std::is_convertible_v<T, curl_conv_callback>, "expected curl_conv_callback");
  } else if constexpr (option == CURLOPT_SEEKFUNCTION) {
    static_assert(std::is_convertible_v<T, curl_seek_callback>, "expected curl_seek_callback");
  } else if constexpr (option == CURLOPT_CHUNK_BGN_FUNCTION) {
    static_assert(std::is_convertible_v<T, curl_chunk_bgn_callback>,
                  "expected curl_chunk_bgn_callback");
  } else if constexpr (option == CURLOPT_CHUNK_END_FUNCTION) {
    static_assert(std::is_convertible_v<T, curl_chunk_end_callback>,
                  "expected curl_chunk_end_callback");
  } else if constexpr (option == CURLOPT_CLOSESOCKETFUNCTION) {
    static_assert(std::is_convertible_v<T, curl_closesocket_callback>,
                  "expected curl_closesocket_callback");
  } else if constexpr (option == CURLOPT_FNMATCH_FUNCTION) {
    static_assert(std::is_convertible_v<T, curl_fnmatch_callback>,
                  "expected curl_fnmatch_callback");
  } else if constexpr (option == CURLOPT_HSTSREADFUNCTION) {
    static_assert(std::is_convertible_v<T, curl_hstsread_callback>,
                  "expected curl_hstsread_callback");
  } else if constexpr (option == CURLOPT_HSTSWRITEFUNCTION) {
    static_assert(std::is_convertible_v<T, curl_hstswrite_callback>,
                  "expected curl_hstswrite_callback");
  } else if constexpr (option == CURLOPT_SSH_HOSTKEYFUNCTION) {
    static_assert(std::is_convertible_v<T, curl_sshhostkeycallback>,
                  "expected curl_sshhostkeycallback");
  } else if constexpr (option == CURLOPT_SSH_KEYFUNCTION) {
    static_assert(std::is_convertible_v<T, curl_sshkeycallback>, "expected curl_sshkeycallback");
  } else if constexpr (option == CURLOPT_INTERLEAVEFUNCTION) {
    static_assert(std::is_convertible_v<T, Wcurl_interleave_callback1>
                      || std::is_convertible_v<T, Wcurl_interleave_callback2>,
                  "expected curl_interleave_callback");
  } else if constexpr (option == CURLOPT_PREREQFUNCTION) {
    static_assert(std::is_convertible_v<T, curl_prereq_callback>, "expected curl_prereq_callback");
  } else if constexpr (option == CURLOPT_TRAILERFUNCTION) {
    static_assert(std::is_convertible_v<T, curl_trailer_callback>,
                  "expected curl_trailer_callback");
  } else if constexpr (curlcheck_cb_data_option(option)) {
    static_assert(is_any_ptr_v<T>, "expected pointer");
  } else if constexpr (option == CURLOPT_ERRORBUFFER) {
    static_assert(std::is_convertible_v<T, char *>, "expected char *");
  } else if constexpr (option == CURLOPT_CURLU) {
    static_assert(std::is_convertible_v<T, CURLU *>, "expected CURLU *");
  } else if constexpr (option == CURLOPT_STDERR) {
    static_assert(std::is_convertible_v<T, FILE *>, "expected FILE *");
  } else if constexpr (curlcheck_postfields_option(option)) {
    static_assert(std::is_convertible_v<T, void *> || std::is_convertible_v<T, const char *>
                      || std::is_convertible_v<T, unsigned char *>,
                  "expected void *, char *, or unsigned char *");
  } else if constexpr (option == CURLOPT_HTTPPOST) {
    static_assert(std::is_convertible_v<T, curl_httppost *>, "expected curl_httppost *");
  } else if constexpr (option == CURLOPT_MIMEPOST) {
    static_assert(std::is_convertible_v<T, curl_mime *>, "expected curl_mime *");
  } else if constexpr (curlcheck_slist_option(option)) {
    static_assert(std::is_convertible_v<T, curl_slist *>, "expected curl_slist *");
  } else if constexpr (option == CURLOPT_SHARE) {
    static_assert(std::is_convertible_v<T, CURLSH *>, "expected CURLSH *");
  }
}

template <CURLINFO info, typename T>
constexpr void check_curl_info() {
  if constexpr (curlcheck_string_info(info)) {
    static_assert(std::is_convertible_v<T, char **>, "expected char **");
  } else if constexpr (curlcheck_long_info(info)) {
    static_assert(std::is_convertible_v<T, long *>, "expected long *");
  } else if constexpr (curlcheck_double_info(info)) {
    static_assert(std::is_convertible_v<T, double *>, "expected double *");
  } else if constexpr (curlcheck_slist_info(info)) {
    static_assert(std::is_convertible_v<T, curl_slist **>, "expected curl_slist **");
  } else if constexpr (curlcheck_tlssessioninfo_info(info)) {
    static_assert(std::is_convertible_v<T, curl_tlssessioninfo **>,
                  "expected curl_tlssessioninfo **");
  } else if constexpr (curlcheck_certinfo_info(info)) {
    static_assert(std::is_convertible_v<T, curl_certinfo **>, "expected curl_certinfo **");
  } else if constexpr (curlcheck_socket_info(info)) {
    static_assert(std::is_convertible_v<T, curl_socket_t *>, "expected curl_socket_t *");
  } else if constexpr (curlcheck_off_t_info(info)) {
    static_assert(std::is_convertible_v<T, curl_off_t *>, "expected curl_off_t *");
  }
}

template <CURLMoption option, typename T>
constexpr void check_curl_multi_option() {
  if constexpr (curlcheck_long_option(option)) {
    static_assert(std::is_convertible_v<T, long>, "expected long");
  } else if constexpr (curlcheck_off_t_option(option)) {
    static_assert(std::is_convertible_v<T, curl_off_t>, "expected curl_off_t");
  } else if constexpr (curlcheck_multicb_data_option(option)) {
    static_assert(is_any_ptr_v<T>, "expected pointer");
  } else if constexpr (curlcheck_charpp_option(option)) {
    static_assert(std::is_convertible_v<T, char **>, "expected char **");
  } else if constexpr (option == CURLMOPT_NOTIFYFUNCTION) {
    static_assert(std::is_convertible_v<T, curl_notify_callback>, "expected curl_notify_callback");
  } else if constexpr (option == CURLMOPT_PUSHFUNCTION) {
    static_assert(std::is_convertible_v<T, curl_push_callback>, "expected curl_push_callback");
  } else if constexpr (option == CURLMOPT_SOCKETFUNCTION) {
    static_assert(std::is_convertible_v<T, curl_socket_callback>, "expected curl_socket_callback");
  } else if constexpr (option == CURLMOPT_TIMERFUNCTION) {
    static_assert(std::is_convertible_v<T, curl_multi_timer_callback>,
                  "expected curl_multi_timer_callback");
  }
}

template <CURLSHoption option, typename T>
constexpr void check_curl_share_option() {
  if constexpr (option == CURLSHOPT_SHARE || option == CURLSHOPT_UNSHARE) {
    static_assert(std::is_convertible_v<T, curl_lock_data>, "expected curl_lock_data");
  } else if constexpr (option == CURLSHOPT_LOCKFUNC) {
    static_assert(std::is_convertible_v<T, curl_lock_function>, "expected curl_lock_function");
  } else if constexpr (option == CURLSHOPT_UNLOCKFUNC) {
    static_assert(std::is_convertible_v<T, curl_unlock_function>, "expected curl_unlock_function");
  } else if constexpr (option == CURLSHOPT_USERDATA) {
    static_assert(is_any_ptr_v<T>, "expected pointer");
  }
}

}  // namespace detail

class CurlString : public detail::CurlPtr<char, curl_free> {
 public:
  CurlString() noexcept = default;

  [[nodiscard]]
  const char *c_str() const noexcept {
    return ptr_;
  }

 private:
  explicit CurlString(char *value) noexcept : detail::CurlPtr<char, curl_free>(value) {}

  friend class Easy;
};

class Url : public detail::CurlPtr<CURLU, curl_url_cleanup> {
 public:
  Url() noexcept = default;

  static Url create() noexcept { return Url(curl_url()); }

  [[nodiscard]]
  Url dup() const {
    return Url(curl_url_dup(ptr_));
  }

  CURLUcode get(CURLUPart what, char **part, unsigned int flags) const {
    return curl_url_get(ptr_, what, part, flags);
  }

  CURLUcode set(CURLUPart what, const char *part, unsigned int flags) const {
    return curl_url_set(ptr_, what, part, flags);
  }

  [[nodiscard]]
  static const char *strerror(CURLUcode error) noexcept {
    return curl_url_strerror(error);
  }

 private:
  explicit Url(CURLU *handle) noexcept : detail::CurlPtr<CURLU, curl_url_cleanup>(handle) {}
};

class Slist : public detail::CurlPtr<curl_slist, curl_slist_free_all> {
 public:
  Slist() noexcept = default;

  // Take ownership of a list created by curl_slist_append and friends.
  static Slist adopt(curl_slist *list) noexcept { return Slist(list); }

  [[nodiscard]]
  bool append(const char *data) noexcept {
    curl_slist *list = curl_slist_append(ptr_, data);
    if (list == nullptr) {
      return false;
    }
    // curl_slist_append returns the same head when the list already exists;
    // reset() would free the list we just extended.
    if (list != ptr_) {
      reset(list);
    }
    return true;
  }

 private:
  explicit Slist(curl_slist *list) noexcept
      : detail::CurlPtr<curl_slist, curl_slist_free_all>(list) {}
};

class Share : public detail::CurlPtr<CURLSH, curl_share_cleanup> {
 public:
  Share() noexcept = default;

  static Share create() noexcept { return Share(curl_share_init()); }

  template <CURLSHoption option, typename T>
  CURLSHcode setopt(T value) const {
    detail::check_curl_share_option<option, T>();
    return (curl_share_setopt)(ptr_, option, value);
  }

  [[nodiscard]]
  static const char *strerror(CURLSHcode error) noexcept {
    return curl_share_strerror(error);
  }

 private:
  explicit Share(CURLSH *handle) noexcept : detail::CurlPtr<CURLSH, curl_share_cleanup>(handle) {}
};

class Easy : public detail::CurlPtr<CURL, curl_easy_cleanup> {
 public:
  Easy() noexcept = default;

  static Easy create() noexcept { return Easy(curl_easy_init()); }

  [[nodiscard]]
  Easy dup() const {
    return Easy(curl_easy_duphandle(ptr_));
  }

  void reset_options() { curl_easy_reset(ptr_); }

  CURLcode perform() const { return curl_easy_perform(ptr_); }

  template <CURLINFO info, typename T>
  CURLcode getinfo(T value) const {
    detail::check_curl_info<info, T>();
    return (curl_easy_getinfo)(ptr_, info, value);
  }

  template <CURLoption option, typename T>
  CURLcode setopt(T value) const {
    detail::check_curl_option<option, T>();
    return (curl_easy_setopt)(ptr_, option, value);
  }

  CURLcode recv(void *buffer, size_t buflen, size_t *n) const {
    return curl_easy_recv(ptr_, buffer, buflen, n);
  }

  CURLcode send(const void *buffer, size_t buflen, size_t *n) const {
    return curl_easy_send(ptr_, buffer, buflen, n);
  }

  CURLcode upkeep() const { return curl_easy_upkeep(ptr_); }

  [[nodiscard]]
  CurlString escape(const char *string, int length) const {
    return CurlString(curl_easy_escape(ptr_, string, length));
  }

  [[nodiscard]]
  CurlString unescape(const char *string, int inlength, int *outlength) const {
    return CurlString(curl_easy_unescape(ptr_, string, inlength, outlength));
  }

  CURLHcode header(const char *name, size_t nameindex, unsigned int origin, int request,
                   curl_header **hout) const {
    return curl_easy_header(ptr_, name, nameindex, origin, request, hout);
  }

  [[nodiscard]]
  curl_header *next_header(unsigned int origin, int request, curl_header *prev) const {
    return curl_easy_nextheader(ptr_, origin, request, prev);
  }

  CURLcode pause(int action) const { return curl_easy_pause(ptr_, action); }

  CURLcode ssls_import(const char *session_key, const unsigned char *shmac, size_t shmac_len,
                       const unsigned char *sdata, size_t sdata_len) const {
    return curl_easy_ssls_import(ptr_, session_key, shmac, shmac_len, sdata, sdata_len);
  }

  CURLcode ssls_export(curl_ssls_export_cb *export_fn, void *userptr) const {
    return curl_easy_ssls_export(ptr_, export_fn, userptr);
  }

  CURLcode ws_recv(void *buffer, size_t buflen, size_t *recv, const curl_ws_frame **metap) const {
    return curl_ws_recv(ptr_, buffer, buflen, recv, metap);
  }

  CURLcode ws_send(const void *buffer, size_t buflen, size_t *sent, curl_off_t fragsize,
                   unsigned int flags) const {
    return curl_ws_send(ptr_, buffer, buflen, sent, fragsize, flags);
  }

  CURLcode ws_start_frame(unsigned int flags, curl_off_t frame_len) const {
    return curl_ws_start_frame(ptr_, flags, frame_len);
  }

  [[nodiscard]]
  const curl_ws_frame *ws_meta() const {
    return curl_ws_meta(ptr_);
  }

  [[nodiscard]]
  static const char *strerror(CURLcode error) noexcept {
    return curl_easy_strerror(error);
  }

 private:
  explicit Easy(CURL *handle) noexcept : detail::CurlPtr<CURL, curl_easy_cleanup>(handle) {}
};

class Mime;

class MimePart {
 public:
  constexpr MimePart() noexcept : ptr_(nullptr) {}

  [[nodiscard]]
  curl_mimepart *raw_ptr() const noexcept {
    return ptr_;
  }

  explicit operator bool() const noexcept { return ptr_ != nullptr; }

  CURLcode name(const char *name) const { return curl_mime_name(ptr_, name); }

  CURLcode filename(const char *filename) const { return curl_mime_filename(ptr_, filename); }

  CURLcode type(const char *mimetype) const { return curl_mime_type(ptr_, mimetype); }

  CURLcode encoder(const char *encoding) const { return curl_mime_encoder(ptr_, encoding); }

  CURLcode data(const char *data, size_t datasize) const {
    return curl_mime_data(ptr_, data, datasize);
  }

  CURLcode filedata(const char *filename) const { return curl_mime_filedata(ptr_, filename); }

  CURLcode data_cb(curl_off_t datasize, curl_read_callback readfunc, curl_seek_callback seekfunc,
                   curl_free_callback freefunc, void *arg) const {
    return curl_mime_data_cb(ptr_, datasize, readfunc, seekfunc, freefunc, arg);
  }

  CURLcode headers(Slist &headers) const { return curl_mime_headers(ptr_, headers.raw_ptr(), 0); }

  CURLcode headers(Slist &&headers) const {
    CURLcode code = curl_mime_headers(ptr_, headers.raw_ptr(), 1);
    if (code == CURLE_OK) {
      (void)headers.release();
    }
    return code;
  }

  CURLcode subparts(Mime &&subparts) const;

 private:
  explicit constexpr MimePart(curl_mimepart *part) noexcept : ptr_(part) {}

  curl_mimepart *ptr_;

  friend class Mime;
};

class Mime : public detail::CurlPtr<curl_mime, curl_mime_free> {
 public:
  Mime() noexcept = default;

  static Mime create(Easy &easy) noexcept { return Mime(curl_mime_init(easy.raw_ptr())); }

  [[nodiscard]]
  MimePart add_part() const noexcept {
    return MimePart(curl_mime_addpart(ptr_));
  }

 private:
  explicit Mime(curl_mime *handle) noexcept : detail::CurlPtr<curl_mime, curl_mime_free>(handle) {}
};

inline CURLcode MimePart::subparts(Mime &&subparts) const {
  CURLcode code = curl_mime_subparts(ptr_, subparts.raw_ptr());
  if (code == CURLE_OK) {
    (void)subparts.release();
  }
  return code;
}

class Multi : public detail::CurlPtr<CURLM, curl_multi_cleanup> {
 public:
  Multi() noexcept = default;

  static Multi create() noexcept { return Multi(curl_multi_init()); }

  template <CURLMoption option, typename T>
  CURLMcode setopt(T value) const {
    detail::check_curl_multi_option<option, T>();
    return (curl_multi_setopt)(ptr_, option, value);
  }

  CURLMcode add_handle(Easy &easy) const { return curl_multi_add_handle(ptr_, easy.raw_ptr()); }

  CURLMcode remove_handle(Easy &easy) const {
    return curl_multi_remove_handle(ptr_, easy.raw_ptr());
  }

  CURLMcode perform(int *running_handles) const {
    return curl_multi_perform(ptr_, running_handles);
  }

  CURLMsg *info_read(int *msgs_in_queue) const { return curl_multi_info_read(ptr_, msgs_in_queue); }

  [[nodiscard]]
  static const char *strerror(CURLMcode error) noexcept {
    return curl_multi_strerror(error);
  }

  CURLMcode timeout(long *timeout_ms) const { return curl_multi_timeout(ptr_, timeout_ms); }

  CURLMcode socket_action(curl_socket_t s, int ev_bitmask, int *running_handles) const {
    return curl_multi_socket_action(ptr_, s, ev_bitmask, running_handles);
  }

  CURLMcode fdset(fd_set *read_fd_set, fd_set *write_fd_set, fd_set *exc_fd_set,
                  int *max_fd) const {
    return curl_multi_fdset(ptr_, read_fd_set, write_fd_set, exc_fd_set, max_fd);
  }

  CURLMcode wait(curl_waitfd extra_fds[], unsigned int extra_nfds, int timeout_ms, int *ret) const {
    return curl_multi_wait(ptr_, extra_fds, extra_nfds, timeout_ms, ret);
  }

  CURLMcode poll(curl_waitfd extra_fds[], unsigned int extra_nfds, int timeout_ms, int *ret) const {
    return curl_multi_poll(ptr_, extra_fds, extra_nfds, timeout_ms, ret);
  }

  CURLMcode wakeup() const { return curl_multi_wakeup(ptr_); }

  CURLMcode assign(curl_socket_t sockfd, void *sockp) const {
    return curl_multi_assign(ptr_, sockfd, sockp);
  }

  [[nodiscard]]
  std::vector<CURL *> get_handles() const {
    CURL **handles = curl_multi_get_handles(ptr_);
    if (handles == nullptr) {
      return {};
    }
    std::vector<CURL *> result;
    for (CURL **p = handles; *p != nullptr; ++p) {
      result.push_back(*p);
    }
    curl_free(handles);
    return result;
  }

  CURLMcode get_offt(CURLMinfo_offt info, curl_off_t *pvalue) const {
    return curl_multi_get_offt(ptr_, info, pvalue);
  }

  CURLMcode waitfds(curl_waitfd *ufds, unsigned int size, unsigned int *fd_count) const {
    return curl_multi_waitfds(ptr_, ufds, size, fd_count);
  }

  CURLMcode notify_enable(unsigned int notification) const {
    return curl_multi_notify_enable(ptr_, notification);
  }

  CURLMcode notify_disable(unsigned int notification) const {
    return curl_multi_notify_disable(ptr_, notification);
  }

 private:
  explicit Multi(CURLM *handle) noexcept : detail::CurlPtr<CURLM, curl_multi_cleanup>(handle) {}
};
}  // namespace curl