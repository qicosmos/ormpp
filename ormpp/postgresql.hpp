//
// Created by qiyu on 10/30/17.
//

#ifndef ORM_POSTGRESQL_HPP
#define ORM_POSTGRESQL_HPP

#include <libpq-fe.h>

#include <climits>
#include <deque>
#include <memory>
#include <optional>
#include <stdexcept>
#include <string>
#include <type_traits>
#include <vector>

#include "iguana/detail/charconv.h"
#include "query.hpp"

using namespace std::string_literals;

namespace ormpp {
class postgresql {
 public:
  static constexpr DBType db_type_v = DBType::postgresql;

  ~postgresql() { disconnect(); }

  bool has_error() const { return has_error_; }

  static void reset_error() {
    has_error_ = false;
    last_error_ = {};
  }

  static void set_last_error(std::string last_error) {
    has_error_ = true;
    last_error_ = std::move(last_error);
    std::cout << last_error_ << std::endl;
  }

  std::string get_last_error() const { return last_error_; }

  // ip, user, pwd, db, timeout  the sequence must be fixed like this
  bool connect(
      const std::tuple<std::string, std::string, std::string, std::string,
                       std::optional<int>, std::optional<int>> &tp) {
    reset_error();
    auto sql = generate_conn_sql(tp);
#ifdef ORMPP_ENABLE_LOG
    std::cout << sql << std::endl;
#endif
    con_ = PQconnectdb(sql.data());
    if (PQstatus(con_) != CONNECTION_OK) {
      set_last_error(PQerrorMessage(con_));
      return false;
    }
    return true;
  }

  bool connect(const std::string &host, const std::string &user,
               const std::string &passwd, const std::string &db,
               const std::optional<int> &timeout,
               const std::optional<int> &port) {
    return connect(std::make_tuple(host, user, passwd, db, timeout, port));
  }

  template <typename... Args>
  bool disconnect(Args &&...args) {
    if (con_ != nullptr) {
      PQfinish(con_);
      con_ = nullptr;
    }
    return true;
  }

  bool ping() { return (PQstatus(con_) == CONNECTION_OK); }

  template <typename T, typename... Args>
  bool create_datatable(Args &&...args) {
    std::string sql = generate_createtb_sql<T>(std::forward<Args>(args)...);
#ifdef ORMPP_ENABLE_LOG
    std::cout << sql << std::endl;
#endif
    res_ = PQexec(con_, sql.data());
    auto guard = guard_statment(res_);
    return PQresultStatus(res_) == PGRES_COMMAND_OK;
  }

  template <typename T>
  bool drop_table() {
    return execute(std::string("DROP TABLE IF EXISTS ")
                       .append(get_short_struct_name<T>()));
  }

  template <typename T>
  bool truncate_table() {
    return execute(
        std::string("TRUNCATE TABLE ").append(get_short_struct_name<T>()));
  }

  template <typename T, typename... Args>
  int insert(const T &t, Args &&...args) {
    return insert_impl(OptType::insert, t, std::forward<Args>(args)...);
  }

  template <typename T, typename... Args>
  int insert(const std::vector<T> &v, Args &&...args) {
    return insert_impl(OptType::insert, v, std::forward<Args>(args)...);
  }

  template <typename T, typename... Args>
  int replace(const T &t, Args &&...args) {
    return insert_impl(OptType::replace, t, std::forward<Args>(args)...);
  }

  template <typename T, typename... Args>
  int replace(const std::vector<T> &v, Args &&...args) {
    return insert_impl(OptType::replace, v, std::forward<Args>(args)...);
  }

  template <auto... members, typename T, typename... Args>
  int update(const T &t, Args &&...args) {
    return update_impl<members...>(t, std::forward<Args>(args)...);
  }

  template <auto... members, typename T, typename... Args>
  int update(const std::vector<T> &v, Args &&...args) {
    return update_impl<members...>(v, std::forward<Args>(args)...);
  }

  template <typename T, typename... Args>
  uint64_t get_insert_id_after_insert(const T &t, Args &&...args) {
    auto res = insert_or_update_impl(t, generate_insert_sql<T>(db_type_v, true),
                                     OptType::insert, true);
    return res.has_value() ? res.value() : 0;
  }

  template <typename T, typename... Args>
  uint64_t get_insert_id_after_insert(const std::vector<T> &v, Args &&...args) {
    auto res = insert_or_update_impl(v, generate_insert_sql<T>(db_type_v, true),
                                     OptType::insert, true);
    return res.has_value() ? res.value() : 0;
  }

  template <typename T, typename... Args>
  constexpr bool delete_records(Args &&...where_conditon) {
    auto sql = generate_delete_sql<T>(db_type_v,
                                      std::forward<Args>(where_conditon)...);
    return execute(sql);
  }

  template <typename T, typename... Args>
  uint64_t delete_records_s(const std::string &str, Args &&...args) {
    auto sql = generate_delete_sql<T>(db_type_v, str);
#ifdef ORMPP_ENABLE_LOG
    std::cout << sql << std::endl;
#endif
    if constexpr (sizeof...(Args) > 0) {
      if (!prepare<T>(sql))
        return 0;

      size_t index = 0;
      std::vector<std::optional<std::vector<char>>> param_values;
      (set_param_values(param_values, args), ...);
      auto param_values_buf = make_param_value_buffers(param_values);
      res_ = PQexecPrepared(con_, "", (int)param_values.size(),
                            param_values_buf.data(), NULL, NULL, 0);
    }
    else {
      res_ = PQexec(con_, sql.data());
    }

    auto guard = guard_statment(res_);
    if (PQresultStatus(res_) != PGRES_COMMAND_OK) {
      return 0;
    }
    return std::strtoull(PQcmdTuples(res_), nullptr, 10);
  }

  template <typename T, typename... Args>
  std::enable_if_t<iguana::ylt_refletable_v<T>, std::vector<T>> query_s(
      const std::string &str, Args &&...args) {
    string_view_storage_.clear();
    std::string sql =
        contains_select(str) ? str : generate_query_sql<T>(db_type_v, str);
#ifdef ORMPP_ENABLE_LOG
    std::cout << sql << std::endl;
#endif
    if constexpr (sizeof...(Args) > 0) {
      if (!prepare<T>(sql))
        return {};

      size_t index = 0;
      std::vector<std::optional<std::vector<char>>> param_values;
      (set_param_values(param_values, args), ...);
      auto param_values_buf = make_param_value_buffers(param_values);
      res_ = PQexecPrepared(con_, "", (int)param_values.size(),
                            param_values_buf.data(), NULL, NULL, 0);
    }
    else {
      res_ = PQexec(con_, sql.data());
    }

    auto guard = guard_statment(res_);
    if (PQresultStatus(res_) != PGRES_TUPLES_OK) {
      return {};
    }

    std::vector<T> v;
    auto ntuples = PQntuples(res_);

    for (auto i = 0; i < ntuples; i++) {
      T t = {};
      ylt::reflection::for_each(
          t, [this, i](auto &field, auto /*name*/, auto index) {
            assign(field, i, index);
          });
      v.push_back(std::move(t));
    }

    return v;
  }

  template <typename T, typename... Args>
  std::enable_if_t<iguana::non_ylt_refletable_v<T>, std::vector<T>> query_s(
      const std::string &sql, Args &&...args) {
    string_view_storage_.clear();
    static_assert(iguana::is_tuple<T>::value);
#ifdef ORMPP_ENABLE_LOG
    std::cout << sql << std::endl;
#endif
    if constexpr (sizeof...(Args) > 0) {
      if (!prepare<T>(sql))
        return {};

      size_t index = 0;
      std::vector<std::optional<std::vector<char>>> param_values;
      (set_param_values(param_values, args), ...);
      auto param_values_buf = make_param_value_buffers(param_values);
      res_ = PQexecPrepared(con_, "", (int)param_values.size(),
                            param_values_buf.data(), NULL, NULL, 0);
    }
    else {
      res_ = PQexec(con_, sql.data());
    }

    auto guard = guard_statment(res_);
    if (PQresultStatus(res_) != PGRES_TUPLES_OK) {
      return {};
    }

    std::vector<T> v;
    auto ntuples = PQntuples(res_);

    for (auto i = 0; i < ntuples; i++) {
      T tp = {};
      size_t index = 0;
      ormpp::for_each(
          tp,
          [this, i, &index](auto &item, auto /*index*/) {
            using U = ylt::reflection::remove_cvref_t<decltype(item)>;
            if constexpr (iguana::ylt_refletable_v<U>) {
              U t = {};
              ylt::reflection::for_each(
                  t, [this, &index, &t, i](auto &field, auto /*name*/,
                                           auto /*index*/) {
                    assign(field, (int)i, index++);
                  });
              item = std::move(t);
            }
            else {
              assign(item, (int)i, index++);
            }
          },
          std::make_index_sequence<std::tuple_size_v<T>>{});

      if (index > 0)
        v.push_back(std::move(tp));
    }

    return v;
  }

  template <typename... Args>
  auto select(Args... args) {
    return ormpp::select(this, args...);
  }

  auto select_all() { return ormpp::select_all(this); }

  template <typename T>
  auto make_update() {
    return ormpp::make_update_builder<T>(this);
  }

  template <typename T>
  auto make_delete() {
    return ormpp::make_delete_builder<T>(this);
  }

  template <typename T>
  auto make_create_table() {
    return ormpp::make_create_table_builder<T>(this);
  }

  template <typename T>
  auto make_alter_table() {
    return ormpp::make_alter_table_builder<T>(this);
  }

  template <typename T, typename... Args>
  std::enable_if_t<iguana::ylt_refletable_v<T>, std::vector<T>> query(
      Args &&...args) {
    string_view_storage_.clear();
    std::string sql = generate_query_sql<T>(db_type_v, args...);
#ifdef ORMPP_ENABLE_LOG
    std::cout << sql << std::endl;
#endif
    res_ = PQexec(con_, sql.data());
    auto guard = guard_statment(res_);
    if (PQresultStatus(res_) != PGRES_TUPLES_OK) {
      return {};
    }

    std::vector<T> v;
    auto ntuples = PQntuples(res_);

    for (auto i = 0; i < ntuples; i++) {
      T t = {};
      ylt::reflection::for_each(
          t, [this, i](auto &field, auto /*name*/, auto index) {
            assign(field, i, index);
          });
      v.push_back(std::move(t));
    }

    return v;
  }

  template <typename T, typename Arg, typename... Args>
  std::enable_if_t<iguana::non_ylt_refletable_v<T>, std::vector<T>> query(
      const Arg &s, Args &&...args) {
    string_view_storage_.clear();
    static_assert(iguana::is_tuple<T>::value);
    constexpr auto SIZE = std::tuple_size_v<T>;
    std::string sql = s;
    constexpr auto Args_Size = sizeof...(Args);
    if (Args_Size != 0) {
      if (Args_Size != std::count(sql.begin(), sql.end(), '$'))
        return {};

      sql = get_sql(sql, std::forward<Args>(args)...);
    }

    res_ = PQexec(con_, sql.data());
    auto guard = guard_statment(res_);
    if (PQresultStatus(res_) != PGRES_TUPLES_OK) {
      return {};
    }

    std::vector<T> v;
    auto ntuples = PQntuples(res_);

    for (auto i = 0; i < ntuples; i++) {
      T tp = {};
      int index = 0;
      ormpp::for_each(
          tp,
          [this, i, &index](auto &item, auto /*index*/) {
            using U = ylt::reflection::remove_cvref_t<decltype(item)>;
            if constexpr (iguana::ylt_refletable_v<U>) {
              U t = {};
              ylt::reflection::for_each(
                  t, [this, &index, i](auto &field, auto /*name*/,
                                       auto /*index*/) {
                    assign(field, (int)i, index++);
                  });
              item = std::move(t);
            }
            else {
              assign(item, (int)i, index++);
            }
          },
          std::make_index_sequence<SIZE>{});

      if (index > 0)
        v.push_back(std::move(tp));
    }

    return v;
  }

  // just support execute string sql without placeholders
  bool execute(const std::string &sql) {
#ifdef ORMPP_ENABLE_LOG
    std::cout << sql << std::endl;
#endif
    res_ = PQexec(con_, sql.data());
    auto guard = guard_statment(res_);
    if (PQresultStatus(res_) == PGRES_COMMAND_OK) {
      last_affect_rows_ = (int)std::strtoull(PQcmdTuples(res_), nullptr, 10);
      return true;
    }
    last_affect_rows_ = 0;
    return false;
  }

  int get_last_affect_rows() { return last_affect_rows_; }

  // transaction
  void set_enable_transaction(bool enable) { transaction_ = enable; }

  bool begin() {
    res_ = PQexec(con_, "begin;");
    auto guard = guard_statment(res_);
    return PQresultStatus(res_) == PGRES_COMMAND_OK;
  }

  bool commit() {
    res_ = PQexec(con_, "commit;");
    auto guard = guard_statment(res_);
    return PQresultStatus(res_) == PGRES_COMMAND_OK;
  }

  bool rollback() {
    res_ = PQexec(con_, "rollback;");
    auto guard = guard_statment(res_);
    return PQresultStatus(res_) == PGRES_COMMAND_OK;
  }

 private:
  std::string generate_conn_sql(
      const std::tuple<std::string, std::string, std::string, std::string,
                       std::optional<int>, std::optional<int>> &tp) {
    std::string params;
    params.append("host=").append(std::get<0>(tp)).append(" ");
    params.append("user=").append(std::get<1>(tp)).append(" ");
    params.append("password=").append(std::get<2>(tp)).append(" ");
    params.append("dbname=").append(std::get<3>(tp)).append(" ");
    if (std::get<4>(tp).has_value()) {
      params.append("connect_timeout=")
          .append(std::to_string(std::get<4>(tp).value()))
          .append(" ");
    }
    if (std::get<5>(tp).has_value()) {
      params.append("port=")
          .append(std::to_string(std::get<5>(tp).value()))
          .append(" ");
    }
    params.pop_back();
    return params;
  }

  template <typename T, typename... Args>
  std::string generate_createtb_sql(Args &&...args) {
    std::set<std::string> not_null;
    std::set<std::string> unique;
    std::set<std::string> auto_primary_key;
    std::set<std::string> primary_keys;

    std::string_view auto_key = get_auto_key<T>();
    if (!auto_key.empty()) {
      auto_primary_key.insert(std::string(auto_key));
    }

    // 宏定义的conflict keys作为联合主键，优先级比ormpp_key更高
    auto pks = get_conflict_keys<T>(db_type_v);
    if (!pks.empty()) {
      for (auto &key : pks) {
        primary_keys.insert(key);
      }
    }

    if constexpr (sizeof...(Args) > 0) {
      ylt::reflection::for_each(std::make_tuple(args...), [&](auto &item) {
        using U = std::decay_t<decltype(item)>;
        if constexpr (std::is_same_v<ormpp_auto_key, U>) {
          auto_primary_key.insert(item.fields);
        }
        else if constexpr (std::is_same_v<ormpp_key, U>) {
          if (pks.empty())
            primary_keys.insert(item.fields);
        }
        else if constexpr (std::is_same_v<ormpp_not_null, U>) {
          for (auto &name : item.fields) {
            not_null.insert(name);
          }
        }
        else if constexpr (std::is_same_v<ormpp_unique, U>) {
          if (item.fields.size() > 1) {
            std::string str;
            for (auto &name : item.fields) {
              str.append(name).append(",");
            }
            str.pop_back();
            unique.insert(str);
          }
          else {
            unique.insert(*item.fields.begin());
          }
        }
      });
    }

    auto table_name = get_short_struct_name<T>();
    const auto type_name_arr = get_type_names<T>(DBType::postgresql);

    std::string sql;
    sql.append("CREATE TABLE IF NOT EXISTS ").append(table_name).append("(");
    T t;
    ylt::reflection::for_each(t, [&](auto &field, auto name, size_t index) {
      using item_type = std::decay_t<decltype(field)>;
      std::string type_str = type_name_arr[index];
      sql.append(name).append(" ").append(type_str);

      std::string str_name(name);

      if (!auto_primary_key.empty() &&
          auto_primary_key.find(str_name) != auto_primary_key.end()) {
        // remove additional type str for auto key
        for (int i = 0; i < type_str.size(); i++) {
          sql.pop_back();
        }
        if (type_str == "bigint") {
          sql.append(" bigserial ");
        }
        else {
          sql.append(" serial ");
        }
        auto_key = name;
        auto_primary_key.clear();
      }
      else if (!not_null.empty() && not_null.find(str_name) != not_null.end()) {
        sql.append(" NOT NULL");
        not_null.erase(str_name);
      }

      sql.append(",");
    });

    if (!auto_key.empty()) {
      sql.append("PRIMARY KEY (").append(auto_key).append("),");
    }
    else if (!primary_keys.empty()) {
      sql.append("PRIMARY KEY (");
      for (auto key : primary_keys) {
        sql.append(key).append(",");
      }
      sql.pop_back();
      sql.append("),");
    }

    for (auto &name : unique) {
      sql.append("UNIQUE (").append(name).append("),");
    }
    sql.pop_back();
    sql.append(")");

    return sql;
  }

  template <typename T>
  bool prepare(const std::string &sql) {
#ifdef ORMPP_ENABLE_LOG
    std::cout << sql << std::endl;
#endif
    // Parameter types are inferred by PostgreSQL, so the count must not be
    // based on reflected members: inserts can omit auto and default fields.
    res_ = PQprepare(con_, "", sql.data(), 0, nullptr);
    auto guard = guard_statment(res_);
    return PQresultStatus(res_) == PGRES_COMMAND_OK;
  }

  template <auto... members, typename T, typename... Args>
  std::optional<uint64_t> stmt_execute(const T &t, OptType type,
                                       Args &&...args) {
    std::vector<std::optional<std::vector<char>>> param_values;
    constexpr auto arr = indexs_of<members...>();
    if constexpr (sizeof...(members) > 0) {
      (set_param_values(
           param_values,
           ylt::reflection::get<ylt::reflection::index_of<members>()>(t)),
       ...);
    }
    else {
      ylt::reflection::for_each(t, [arr, &param_values, type, this](
                                       auto &field, auto name, auto index) {
        if (type == OptType::insert && is_insert_skipped<T>(name)) {
          return;
        }
        if constexpr (sizeof...(members) > 0) {
          for (auto idx : arr) {
            if (idx == index) {
              set_param_values(param_values, field);
            }
          }
        }
        else {
          set_param_values(param_values, field);
        }
      });
    }

    if constexpr (sizeof...(Args) == 0) {
      if (type == OptType::update) {
        ylt::reflection::for_each(
            t, [&param_values, this](auto &field, auto name, auto /*index*/) {
              if (is_conflict_key<T>(name, db_type_v)) {
                set_param_values(param_values, field);
              }
            });
      }
    }

    auto param_values_buf = make_param_value_buffers(param_values);

    res_ = PQexecPrepared(con_, "", (int)param_values.size(),
                          param_values_buf.data(), NULL, NULL, 0);

    auto guard = guard_statment(res_);
    auto status = PQresultStatus(res_);

    if (status == PGRES_TUPLES_OK) {
      return std::strtoull(PQgetvalue(res_, 0, 0), nullptr, 10);
    }
    else if (status == PGRES_COMMAND_OK) {
      return 1;
    }

    return std::nullopt;
  }

  template <typename T, typename... Args>
  int insert_impl(OptType type, const T &t, Args &&...args) {
    auto res = insert_or_update_impl(
        t,
        generate_insert_sql<T>(db_type_v, type == OptType::insert,
                               std::forward<Args>(args)...),
        type);
    return res.has_value() ? res.value() : INT_MIN;
  }

  template <typename T, typename... Args>
  int insert_impl(OptType type, const std::vector<T> &v, Args &&...args) {
    auto res = insert_or_update_impl(
        v,
        generate_insert_sql<T>(db_type_v, type == OptType::insert,
                               std::forward<Args>(args)...),
        type);
    return res.has_value() ? res.value() : INT_MIN;
  }

  template <auto... members, typename T, typename... Args>
  int update_impl(const T &t, Args &&...args) {
    auto sql = generate_update_sql<T, members...>(db_type_v,
                                                  std::forward<Args>(args)...);
    if (sql.empty()) {
      set_last_error("update requires a conflict key or where condition");
      return INT_MIN;
    }
    auto res = insert_or_update_impl<members...>(t, sql, OptType::update, false,
                                                 std::forward<Args>(args)...);
    return res.has_value() ? res.value() : INT_MIN;
  }

  template <auto... members, typename T, typename... Args>
  int update_impl(const std::vector<T> &v, Args &&...args) {
    auto sql = generate_update_sql<T, members...>(db_type_v,
                                                  std::forward<Args>(args)...);
    if (sql.empty()) {
      set_last_error("update requires a conflict key or where condition");
      return INT_MIN;
    }
    auto res = insert_or_update_impl<members...>(v, sql, OptType::update, false,
                                                 std::forward<Args>(args)...);
    return res.has_value() ? res.value() : INT_MIN;
  }

  template <auto... members, typename T, typename... Args>
  std::optional<uint64_t> insert_or_update_impl(const T &t,
                                                const std::string &sql,
                                                OptType type,
                                                bool get_insert_id = false,
                                                Args &&...args) {
    if (!prepare<T>(get_insert_id
                        ? sql + "returning " +
                              quote_postgresql_identifier(get_auto_key<T>())
                        : sql)) {
      return std::nullopt;
    }

    return stmt_execute<members...>(t, type, std::forward<Args>(args)...);
  }

  template <auto... members, typename T, typename... Args>
  std::optional<uint64_t> insert_or_update_impl(const std::vector<T> &v,
                                                const std::string &sql,
                                                OptType type,
                                                bool get_insert_id = false,
                                                Args &&...args) {
    if (transaction_ && !begin()) {
      return std::nullopt;
    }

    if (!prepare<T>(get_insert_id
                        ? sql + "returning " +
                              quote_postgresql_identifier(get_auto_key<T>())
                        : sql)) {
      return std::nullopt;
    }

    std::optional<uint64_t> res = {0};
    for (auto &item : v) {
      res = stmt_execute<members...>(item, type, std::forward<Args>(args)...);
      if (!res.has_value()) {
        if (transaction_) {
          rollback();
        }
        return std::nullopt;
      }
    }

    if (transaction_ && !commit()) {
      return std::nullopt;
    }

    return get_insert_id ? res : (int)v.size();
  }

  static std::vector<const char *> make_param_value_buffers(
      std::vector<std::optional<std::vector<char>>> &param_values) {
    std::vector<const char *> buffers;
    buffers.reserve(param_values.size());
    for (auto &item : param_values) {
      buffers.push_back(
          !item.has_value() ? nullptr : (item->empty() ? "" : item->data()));
    }
    return buffers;
  }

  template <typename T>
  void set_param_values(
      std::vector<std::optional<std::vector<char>>> &param_values, T &&value) {
    using U = ylt::reflection::remove_cvref_t<T>;
    if constexpr (is_optional_v<U>::value) {
      if (value.has_value()) {
        return set_param_values(param_values, std::move(value.value()));
      }
      else {
        param_values.push_back(std::nullopt);
      }
    }
    else if constexpr (std::is_enum_v<U> && !iguana::is_int64_v<U>) {
      std::vector<char> temp(20, 0);
      iguana::detail::to_chars(temp.data(), static_cast<int>(value));
      param_values.push_back(std::move(temp));
    }
    else if constexpr (std::is_integral_v<U> && !iguana::is_int64_v<U>) {
      std::vector<char> temp(20, 0);
      if constexpr (std::is_same_v<char, U>) {
        temp.front() = value;
      }
      else if constexpr (iguana::is_char_type<U>::value) {
        itoa_fwd(value, temp.data());
      }
      else {
        iguana::detail::to_chars(temp.data(), value);
      }
      param_values.push_back(std::move(temp));
    }
    else if constexpr (iguana::is_int64_v<U>) {
      std::vector<char> temp(65, 0);
      iguana::detail::to_chars(temp.data(), value);
      param_values.push_back(std::move(temp));
    }
    else if constexpr (std::is_floating_point_v<U>) {
      std::vector<char> temp(20, 0);
      sprintf(temp.data(), "%f", value);
      param_values.push_back(std::move(temp));
    }
    else if constexpr (iguana::array_v<U> || std::is_same_v<std::string, U> ||
                       std::is_same_v<std::string_view, U>) {
      std::vector<char> temp(value.size() + 1, '\0');
      if (!value.empty()) {
        std::copy_n(value.data(), value.size(), temp.data());
      }
      param_values.push_back(std::move(temp));
    }
    else if constexpr (is_db_text_type_v<U>) {
      std::vector<char> temp = {};
      std::copy(value.data(), value.data() + value.size(),
                std::back_inserter(temp));
      temp.push_back('\0');
      param_values.push_back(std::move(temp));
    }
    else if constexpr (iguana::c_array_v<U>) {
      std::vector<char> temp = {};
      std::copy(value, value + sizeof(U), std::back_inserter(temp));
      param_values.push_back(std::move(temp));
    }
    else if constexpr (is_blob_type_v<U>) {
      // bytea params travel in text format; hex input keeps them binary safe
      constexpr char hex_digits[] = "0123456789abcdef";
      std::vector<char> temp;
      temp.reserve(value.size() * 2 + 3);
      temp.push_back('\\');
      temp.push_back('x');
      for (char ch : value) {
        auto byte = static_cast<unsigned char>(ch);
        temp.push_back(hex_digits[byte >> 4]);
        temp.push_back(hex_digits[byte & 0x0f]);
      }
      temp.push_back('\0');
      param_values.push_back(std::move(temp));
    }
#ifdef ORMPP_WITH_CSTRING
    else if constexpr (std::is_same_v<CString, U>) {
      std::vector<char> temp = {};
      std::copy(value.GetString(), value.GetString() + value.GetLength() + 1,
                std::back_inserter(temp));
      param_values.push_back(std::move(temp));
    }
#endif
    else {
      static_assert(!sizeof(U), "this type has not supported yet");
    }
  }

  template <typename T>
  void assign(T&& value, int row, int i) {
    if (PQgetisnull(res_, row, i) == 1) {
      value = {};
      return;
    }
    using U = ylt::reflection::remove_cvref_t<T>;
    if constexpr (is_optional_v<U>::value) {
      using value_type = typename U::value_type;
      value_type item;
      assign(item, row, i);
      value = std::move(item);
    }
    else if constexpr (std::is_enum_v<U> && !iguana::is_int64_v<U>) {
      value = static_cast<U>(std::atoi(PQgetvalue(res_, row, i)));
    }
    else if constexpr (std::is_integral_v<U> && !iguana::is_int64_v<U>) {
      value = std::atoi(PQgetvalue(res_, row, i));
    }
    else if constexpr (iguana::is_int64_v<U>) {
      value = std::atoll(PQgetvalue(res_, row, i));
    }
    else if constexpr (std::is_floating_point_v<U>) {
      value = std::atof(PQgetvalue(res_, row, i));
    }
    else if constexpr (std::is_same_v<std::string, U>) {
      value = PQgetvalue(res_, row, i);
    }
    else if constexpr (std::is_same_v<std::string_view, U>) {
      string_view_storage_.emplace_back(
          PQgetvalue(res_, row, i),
          static_cast<std::size_t>(PQgetlength(res_, row, i)));
      value = string_view_storage_.back();
    }
    else if constexpr (is_db_text_type_v<U>) {
      value.value = PQgetvalue(res_, row, i);
    }
    else if constexpr (iguana::array_v<U>) {
      auto p = PQgetvalue(res_, row, i);
      memcpy(value.data(), p, value.size());
    }
    else if constexpr (iguana::c_array_v<U>) {
      auto p = PQgetvalue(res_, row, i);
      memcpy(value, p, sizeof(U));
    }
    else if constexpr (is_blob_type_v<U>) {
      std::size_t len = 0;
      std::unique_ptr<unsigned char, decltype(&PQfreemem)> unescaped(
          PQunescapeBytea(
              reinterpret_cast<const unsigned char*>(PQgetvalue(res_, row, i)),
              &len),
          &PQfreemem);
      if (!unescaped) {
        set_last_error("failed to decode bytea value");
        throw std::runtime_error("failed to decode bytea value");
      }
      value.assign(unescaped.get(), unescaped.get() + len);
    }
#ifdef ORMPP_WITH_CSTRING
    else if constexpr (std::is_same_v<CString, U>) {
      value.SetString(PQgetvalue(res_, row, i));
    }
#endif
    else {
      static_assert(!sizeof(U), "this type has not supported yet");
    }
  }

 private:
  struct guard_statment {
    guard_statment(PGresult *res) : res_(res) { reset_error(); }
    ~guard_statment() {
      if (res_ != nullptr) {
        auto status = PQresultStatus(res_);
        if (status != PGRES_COMMAND_OK && status != PGRES_TUPLES_OK) {
          set_last_error(PQresultErrorMessage(res_));
        }
        PQclear(res_);
      }
    }

   private:
    PGresult *res_ = nullptr;
  };

 private:
  PGconn *con_ = nullptr;
  PGresult *res_ = nullptr;
  std::deque<std::string> string_view_storage_;
  inline static std::string last_error_;
  inline static bool has_error_ = false;
  inline static bool transaction_ = true;
  int last_affect_rows_;
};
}  // namespace ormpp

#endif  // ORM_POSTGRESQL_HPP
