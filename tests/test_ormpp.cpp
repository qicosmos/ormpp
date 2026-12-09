#ifdef ORMPP_ENABLE_MYSQL
#include "mysql.hpp"
#endif

#include "sqlite.hpp"

#ifdef ORMPP_ENABLE_PG
#include "postgresql.hpp"
#endif

#include <atomic>
#include <cstdint>
#include <cstring>
#include <limits>
#include <optional>
#include <string>
#include <thread>

#include "connection_pool.hpp"
#include "dbng.hpp"
#include "doctest.h"
#include "ormpp_cfg.hpp"

using namespace std::string_literals;

using namespace ormpp;
#ifdef ORMPP_ENABLE_PG
const char *password = "123456";
#elif defined(SQLITE_HAS_CODEC)
const char *password = "123456";
#else
const char *password = "";
#endif
const char *ip = "127.0.0.1";
const char *username = "root";
const char *db = "test_ormppdb";

struct person {
  std::string name;
  int age;
  int id;
};
REGISTER_AUTO_KEY(person, id)

struct student {
  int code;
  std::string name;
  char sex;
  int age;
  double dm;
  std::string classroom;
};
REGISTER_CONFLICT_KEY(student, code)

struct simple {
  int id;
  double code;
  int age;
  std::array<char, 128> arr;
};

struct wuliao_index_info {
  int id;
  int number;
  static constexpr std::string_view get_alias_struct_name(wuliao_index_info *) {
    return "yj_wuliaoindex";
  }
};
REGISTER_AUTO_KEY(wuliao_index_info, id)

struct no_key_update_info {
  int id;
  double code;
  int age;
};

struct builder_person {
  std::string name;
  int age;
  int id;
  int score;
};
REGISTER_AUTO_KEY(builder_person, id)

struct mysql_keyword_material_index {
  int id;
  std::string company;
  int group;
  int MaterialNumber;
};
REGISTER_AUTO_KEY(mysql_keyword_material_index, id)

struct insert_default_field {
  int id;
  std::string datetime;
  std::string company;
};
REGISTER_AUTO_KEY(insert_default_field, id)
REGISTER_SKIP_INSERT_FIELD(insert_default_field, datetime)

struct only_default_field {
  int id;
  std::string datetime;
};
REGISTER_AUTO_KEY(only_default_field, id)
REGISTER_SKIP_INSERT_FIELD(only_default_field, datetime)

struct fake_postgresql_db {
  static constexpr DBType db_type_v = DBType::postgresql;
};

struct ormpp_partition_log {
  int id;
  int bucket;
  std::string payload;
};

struct db_field_type_entity {
  int id;
  ormpp::date birthday;
  ormpp::time start_time;
  ormpp::datetime created_at;
  ormpp::timestamp updated_at;
  ormpp::decimal<10, 2> amount;
  std::optional<ormpp::datetime> deleted_at;
  std::optional<ormpp::decimal<12, 4>> ratio;
  std::optional<ormpp::date> renewal_date;
  std::optional<ormpp::time> reminder_time;
};
REGISTER_AUTO_KEY(db_field_type_entity, id)

struct db_lob_type_entity {
  int id;
  ormpp::long_text long_text_col;
  ormpp::long_blob long_blob_col;
};
REGISTER_AUTO_KEY(db_lob_type_entity, id)

struct db_lob_optional_entity {
  int id;
  std::optional<ormpp::long_text> note;
  std::optional<ormpp::long_blob> payload;
};
REGISTER_AUTO_KEY(db_lob_optional_entity, id)

static_assert(!std::is_aggregate_v<ormpp::long_blob>,
              "long_blob must not be an aggregate");
static_assert(!iguana::ylt_refletable_v<ormpp::long_blob>,
              "long_blob must not be treated as a reflectable struct");
static_assert(!iguana::array_v<ormpp::long_blob>,
              "long_blob must not be treated as a fixed array");

struct decimal_order_entity {
  int id;
  ormpp::decimal<10, 2> amount;
};
REGISTER_AUTO_KEY(decimal_order_entity, id)

enum class mysql_optional_state { ready = 7 };

struct optional_scalar_result {
  int id;
  std::optional<int> scalar_value;
  std::optional<mysql_optional_state> enum_value;
};

struct text_result_entity {
  int id;
  std::string first_text;
  std::string second_text;
  std::optional<std::string> nullable_text;
};
REGISTER_AUTO_KEY(text_result_entity, id)

inline db_field_type_entity make_db_field_type_entity(
    bool include_optional_values = false) {
  db_field_type_entity item{};
  item.birthday = "2026-08-23";
  item.start_time = "16:30:45";
  item.created_at = "2026-08-23 16:30:45";
  item.updated_at = "2026-08-23 16:31:00";
  item.amount = "12345678.90";
  if (include_optional_values) {
    item.deleted_at = ormpp::datetime{"2026-08-24 00:00:00"};
    item.ratio = ormpp::decimal<12, 4>{"12.3456"};
    item.renewal_date = ormpp::date{"2026-08-24"};
    item.reminder_time = ormpp::time{"18:30:45"};
  }
  else {
    item.deleted_at = std::nullopt;
    item.ratio = std::nullopt;
    item.renewal_date = std::nullopt;
    item.reminder_time = std::nullopt;
  }
  return item;
}

inline db_field_type_entity make_updated_db_field_type_entity(
    db_field_type_entity item) {
  item.birthday = "2026-08-24";
  item.start_time = "17:31:46";
  item.created_at = "2026-08-24 17:31:46";
  item.updated_at = "2026-08-24 17:32:00";
  item.amount = "87654321.09";
  item.deleted_at = ormpp::datetime{"2026-08-25 00:00:00"};
  item.ratio = ormpp::decimal<12, 4>{"98.7654"};
  item.renewal_date = ormpp::date{"2026-08-25"};
  item.reminder_time = ormpp::time{"19:31:46"};
  return item;
}

inline void check_db_field_type_entity(const db_field_type_entity &actual,
                                       const db_field_type_entity &expected) {
  CHECK(actual.birthday.value == expected.birthday.value);
  CHECK(actual.start_time.value == expected.start_time.value);
  CHECK(actual.created_at.value == expected.created_at.value);
  CHECK(actual.updated_at.value == expected.updated_at.value);
  CHECK(actual.amount.value == expected.amount.value);
  CHECK(actual.deleted_at.has_value() == expected.deleted_at.has_value());
  if (expected.deleted_at.has_value()) {
    CHECK(actual.deleted_at->value == expected.deleted_at->value);
  }
  CHECK(actual.ratio.has_value() == expected.ratio.has_value());
  if (expected.ratio.has_value()) {
    CHECK(actual.ratio->value == expected.ratio->value);
  }
  CHECK(actual.renewal_date.has_value() == expected.renewal_date.has_value());
  if (expected.renewal_date.has_value()) {
    CHECK(actual.renewal_date->value == expected.renewal_date->value);
  }
  CHECK(actual.reminder_time.has_value() == expected.reminder_time.has_value());
  if (expected.reminder_time.has_value()) {
    CHECK(actual.reminder_time->value == expected.reminder_time->value);
  }
}

template <typename DB>
inline void check_db_field_type_crud(DB &database) {
  auto item = make_db_field_type_entity(true);
  CHECK(database.insert(item) == 1);

  auto rows = database.select(ormpp::all)
                  .template from<db_field_type_entity>()
                  .collect();
  REQUIRE(rows.size() == 1);
  check_db_field_type_entity(rows.front(), item);

  auto updated = make_updated_db_field_type_entity(rows.front());
  CHECK(
      database.template update<db_field_type_entity>()
          .set(col(&db_field_type_entity::birthday), updated.birthday)
          .set(col(&db_field_type_entity::start_time), updated.start_time)
          .set(col(&db_field_type_entity::created_at), updated.created_at)
          .set(col(&db_field_type_entity::updated_at), updated.updated_at)
          .set(col(&db_field_type_entity::amount), updated.amount)
          .set(col(&db_field_type_entity::deleted_at), *updated.deleted_at)
          .set(col(&db_field_type_entity::ratio), *updated.ratio)
          .set(col(&db_field_type_entity::renewal_date), *updated.renewal_date)
          .set(col(&db_field_type_entity::reminder_time),
               *updated.reminder_time)
          .where(col(&db_field_type_entity::id) == updated.id)
          .execute() == 1);

  auto updated_rows =
      database.select(ormpp::all)
          .template from<db_field_type_entity>()
          .where(col(&db_field_type_entity::id) == updated.id &&
                 col(&db_field_type_entity::birthday) == updated.birthday &&
                 col(&db_field_type_entity::start_time) == updated.start_time &&
                 col(&db_field_type_entity::created_at) == updated.created_at &&
                 col(&db_field_type_entity::updated_at) == updated.updated_at &&
                 col(&db_field_type_entity::amount) == updated.amount &&
                 col(&db_field_type_entity::deleted_at) ==
                     *updated.deleted_at &&
                 col(&db_field_type_entity::ratio) == *updated.ratio &&
                 col(&db_field_type_entity::renewal_date) ==
                     *updated.renewal_date &&
                 col(&db_field_type_entity::reminder_time) ==
                     *updated.reminder_time)
          .collect();
  REQUIRE(updated_rows.size() == 1);
  check_db_field_type_entity(updated_rows.front(), updated);

  CHECK(database.template remove<db_field_type_entity>()
            .where(col(&db_field_type_entity::id) == updated.id)
            .execute() == 1);
  CHECK(database.select(ormpp::all)
            .template from<db_field_type_entity>()
            .collect()
            .empty());
}

template <typename DB>
inline void check_db_field_type_optional_null(DB &database) {
  auto item = make_db_field_type_entity(false);
  CHECK(database.insert(item) == 1);

  auto rows = database.select(ormpp::all)
                  .template from<db_field_type_entity>()
                  .where(col(&db_field_type_entity::deleted_at).null() &&
                         col(&db_field_type_entity::ratio).null() &&
                         col(&db_field_type_entity::renewal_date).null() &&
                         col(&db_field_type_entity::reminder_time).null())
                  .collect();
  REQUIRE(rows.size() == 1);
  check_db_field_type_entity(rows.front(), item);

  CHECK(database.template remove<db_field_type_entity>()
            .where(col(&db_field_type_entity::id) == rows.front().id)
            .execute() == 1);
  CHECK(database.select(ormpp::all)
            .template from<db_field_type_entity>()
            .collect()
            .empty());
}

template <DBType DbType, typename DB>
inline void check_text_result_buffers(DB &database) {
  REQUIRE(database.template create_table<text_result_entity>()
              .primary_key(col(&text_result_entity::id))
              .auto_increment(col(&text_result_entity::id))
              .execute());
  if constexpr (DbType == DBType::mysql) {
    REQUIRE(
        database.template alter_table<text_result_entity>()
            .modify_column(col(&text_result_entity::first_text), "MEDIUMTEXT")
            .execute());
  }
  CHECK(database.template remove<text_result_entity>().execute_all() >= 0);

  const std::string long_text(65537, 'A');
  CHECK(database.insert(text_result_entity{0, long_text, "row-1-col-2",
                                           std::nullopt}) == 1);
  CHECK(database.insert(text_result_entity{
            0, "", "row-2-col-2", std::optional<std::string>{""}}) == 1);

  auto text_rows = database.select(ormpp::all)
                       .template from<text_result_entity>()
                       .order_by(col(&text_result_entity::id))
                       .collect();
  REQUIRE(text_rows.size() == 2);
  CHECK(text_rows[0].first_text == long_text);
  CHECK(!text_rows[0].nullable_text.has_value());
  CHECK(text_rows[1].first_text.empty());
  REQUIRE(text_rows[1].nullable_text.has_value());
  CHECK(text_rows[1].nullable_text->empty());

  auto null_param_rows =
      database.select(ormpp::all)
          .template from<text_result_entity>()
          .where(col(&text_result_entity::nullable_text).param())
          .collect(std::optional<std::string>{});
  CHECK(null_param_rows.empty());

  using view_row = std::tuple<std::string_view, std::string_view>;
  auto view_rows = database
                       .select(col(&text_result_entity::first_text),
                               col(&text_result_entity::second_text))
                       .template from<text_result_entity>()
                       .order_by(col(&text_result_entity::id))
                       .template collect<view_row>();
  REQUIRE(view_rows.size() == 2);
  CHECK(std::get<0>(view_rows[0]) == long_text);
  CHECK(std::get<1>(view_rows[0]) == "row-1-col-2");
  CHECK(std::get<0>(view_rows[1]).empty());
  CHECK(std::get<1>(view_rows[1]) == "row-2-col-2");
}

TEST_CASE("database field type mappings") {
  auto mysql_types = get_type_names<db_field_type_entity>(DBType::mysql);
  CHECK(mysql_types[1] == "DATE");
  CHECK(mysql_types[2] == "TIME");
  CHECK(mysql_types[3] == "DATETIME");
  CHECK(mysql_types[4] == "TIMESTAMP");
  CHECK(mysql_types[5] == "DECIMAL(10,2)");
  CHECK(mysql_types[6] == "DATETIME");
  CHECK(mysql_types[7] == "DECIMAL(12,4)");
  CHECK(mysql_types[8] == "DATE");
  CHECK(mysql_types[9] == "TIME");

  auto pg_types = get_type_names<db_field_type_entity>(DBType::postgresql);
  CHECK(pg_types[1] == "date");
  CHECK(pg_types[2] == "time");
  CHECK(pg_types[3] == "timestamp");
  CHECK(pg_types[4] == "timestamp");
  CHECK(pg_types[5] == "numeric(10,2)");
  CHECK(pg_types[6] == "timestamp");
  CHECK(pg_types[7] == "numeric(12,4)");
  CHECK(pg_types[8] == "date");
  CHECK(pg_types[9] == "time");

  auto sqlite_types = get_type_names<db_field_type_entity>(DBType::sqlite);
  CHECK(sqlite_types[1] == "TEXT");
  CHECK(sqlite_types[2] == "TEXT");
  CHECK(sqlite_types[3] == "TEXT");
  CHECK(sqlite_types[4] == "TEXT");
  CHECK(sqlite_types[5] == "DECIMAL(10,2)");
  CHECK(sqlite_types[6] == "TEXT");
  CHECK(sqlite_types[7] == "DECIMAL(12,4)");
  CHECK(sqlite_types[8] == "TEXT");
  CHECK(sqlite_types[9] == "TEXT");

  CHECK(get_type_names<optional_scalar_result>(DBType::mysql)[2] == "INTEGER");
  CHECK(get_type_names<optional_scalar_result>(DBType::sqlite)[2] == "INTEGER");
  CHECK(get_type_names<optional_scalar_result>(DBType::postgresql)[2] ==
        "integer");

  auto optional_datetime_condition = col(&db_field_type_entity::deleted_at) >=
                                     ormpp::datetime{"2026-08-24 00:00:00"};
  CHECK(optional_datetime_condition.right == "2026-08-24 00:00:00");
  CHECK(optional_datetime_condition.need_quote);

  auto mysql_lob_types = get_type_names<db_lob_type_entity>(DBType::mysql);
  REQUIRE(mysql_lob_types.size() == 3);
  CHECK(mysql_lob_types[1] == "LONGTEXT");
  CHECK(mysql_lob_types[2] == "LONGBLOB");

  auto pg_lob_types = get_type_names<db_lob_type_entity>(DBType::postgresql);
  REQUIRE(pg_lob_types.size() == 3);
  CHECK(pg_lob_types[1] == "text");
  CHECK(pg_lob_types[2] == "bytea");

  auto sqlite_lob_types = get_type_names<db_lob_type_entity>(DBType::sqlite);
  REQUIRE(sqlite_lob_types.size() == 3);
  CHECK(sqlite_lob_types[1] == "TEXT");
  CHECK(sqlite_lob_types[2] == "BLOB");

  auto long_text_condition =
      col(&db_lob_type_entity::long_text_col) >= ormpp::long_text{"abc"};
  CHECK(long_text_condition.right == "abc");
  CHECK(long_text_condition.need_quote);
}

TEST_CASE("sqlite database field types CRUD") {
  dbng<sqlite> sqlite;
  REQUIRE(sqlite.connect(":memory:"));
  REQUIRE(sqlite.create_datatable<db_field_type_entity>(ormpp_auto_key{"id"}));

  check_db_field_type_crud(sqlite);
  check_db_field_type_optional_null(sqlite);
}

TEST_CASE("sqlite decimal comparisons and ordering use numeric affinity") {
  dbng<sqlite> sqlite;
  REQUIRE(sqlite.connect(":memory:"));
  REQUIRE(sqlite.create_datatable<decimal_order_entity>(ormpp_auto_key{"id"}));
  CHECK(sqlite.insert(std::vector<decimal_order_entity>{
            {0, {"2.00"}}, {0, {"10.00"}}, {0, {"-3.00"}}}) == 3);

  auto greater = sqlite.select(ormpp::all)
                     .from<decimal_order_entity>()
                     .where(col(&decimal_order_entity::amount) >
                            ormpp::decimal<10, 2>{"2.00"})
                     .collect();
  REQUIRE(greater.size() == 1);
  CHECK(greater.front().amount.value == "10.00");

  auto ordered = sqlite.select(ormpp::all)
                     .from<decimal_order_entity>()
                     .order_by(col(&decimal_order_entity::amount))
                     .collect();
  REQUIRE(ordered.size() == 3);
  CHECK(ordered[0].amount.value == "-3.00");
  CHECK(ordered[1].amount.value == "2.00");
  CHECK(ordered[2].amount.value == "10.00");
}

TEST_CASE("sqlite string view results keep per-query storage") {
  dbng<sqlite> sqlite;
  REQUIRE(sqlite.connect(":memory:"));
  check_text_result_buffers<DBType::sqlite>(sqlite);
}

TEST_CASE("mysql database field types CRUD as text values") {
#ifdef ORMPP_ENABLE_MYSQL
  dbng<mysql> mysql;
  if (mysql.connect(ip, username, password, db)) {
    mysql.execute("drop table if exists db_field_type_entity");
    REQUIRE(mysql.create_datatable<db_field_type_entity>(ormpp_auto_key{"id"}));

    check_db_field_type_crud(mysql);
    check_db_field_type_optional_null(mysql);
  }
#endif
}

TEST_CASE("mysql optional scalar result buffers survive null rows") {
#ifdef ORMPP_ENABLE_MYSQL
  dbng<mysql> mysql;
  if (mysql.connect(ip, username, password, db)) {
    REQUIRE(mysql.create_table<optional_scalar_result>()
                .primary_key(col(&optional_scalar_result::id))
                .auto_increment(col(&optional_scalar_result::id))
                .execute());
    CHECK(mysql.remove<optional_scalar_result>().execute_all() >= 0);
    CHECK(mysql.insert(optional_scalar_result{0, std::nullopt, std::nullopt}) ==
          1);
    CHECK(mysql.insert(
              optional_scalar_result{0, 7, mysql_optional_state::ready}) == 1);

    auto rows = mysql.select(ormpp::all)
                    .from<optional_scalar_result>()
                    .order_by(col(&optional_scalar_result::id))
                    .collect();
    REQUIRE(rows.size() == 2);
    CHECK_FALSE(rows[0].scalar_value.has_value());
    CHECK_FALSE(rows[0].enum_value.has_value());
    REQUIRE(rows[1].scalar_value.has_value());
    REQUIRE(rows[1].enum_value.has_value());
    CHECK(*rows[1].scalar_value == 7);
    CHECK(*rows[1].enum_value == mysql_optional_state::ready);

    CHECK(mysql.remove<optional_scalar_result>().execute_all() == 2);
  }
#endif
}

TEST_CASE("postgresql database field types CRUD as text values") {
#ifdef ORMPP_ENABLE_PG
  dbng<postgresql> postgres;
  if (postgres.connect(ip, username, password, db, 5)) {
    postgres.execute("drop table if exists db_field_type_entity");
    REQUIRE(
        postgres.create_datatable<db_field_type_entity>(ormpp_auto_key{"id"}));

    check_db_field_type_crud(postgres);
    check_db_field_type_optional_null(postgres);
    check_text_result_buffers<DBType::postgresql>(postgres);
  }
#endif
}

TEST_CASE("test mysql long string") {
#ifdef ORMPP_ENABLE_MYSQL
  dbng<mysql> mysql;
  if (mysql.connect(ip, username, password, db)) {
    check_text_result_buffers<DBType::mysql>(mysql);
  }
#endif
}

TEST_CASE("sqlite long text and long blob CRUD") {
  dbng<sqlite> sqlite;
  REQUIRE(sqlite.connect(":memory:"));
  REQUIRE(sqlite.create_datatable<db_lob_type_entity>(ormpp_auto_key{"id"}));

  ormpp::long_text text_value;
  text_value.value.reserve(200 * 1024);
  for (int i = 0; i < 200 * 1024; ++i) {
    text_value.value.push_back(static_cast<char>('a' + i % 26));
  }

  ormpp::long_blob blob_value;
  blob_value.resize(100 * 1024);
  for (size_t i = 0; i < blob_value.size(); ++i) {
    blob_value[i] = static_cast<char>(i % 256);
  }

  CHECK(sqlite.insert(db_lob_type_entity{0, text_value, blob_value}) == 1);

  auto rows = sqlite.query_s<db_lob_type_entity>("id=?", 1);
  REQUIRE(rows.size() == 1);
  CHECK(rows.front().long_text_col.value == text_value.value);
  REQUIRE(rows.front().long_blob_col.size() == blob_value.size());
  CHECK(std::memcmp(rows.front().long_blob_col.data(), blob_value.data(),
                    blob_value.size()) == 0);

  CHECK(sqlite.select(ormpp::all)
            .template from<db_lob_type_entity>()
            .where(col(&db_lob_type_entity::long_text_col) == text_value)
            .collect()
            .size() == 1);
}

TEST_CASE("mysql long text and long blob fields") {
#ifdef ORMPP_ENABLE_MYSQL
  dbng<mysql> mysql;
  if (mysql.connect(ip, username, password, db)) {
    CHECK(mysql.drop_table<db_lob_type_entity>());
    REQUIRE(mysql.create_datatable<db_lob_type_entity>(ormpp_auto_key{"id"}));

    ormpp::long_text text_value;
    text_value.value.assign(70000, 'A');
    ormpp::long_blob blob_value;
    blob_value.resize(70000);
    for (size_t i = 0; i < blob_value.size(); ++i) {
      blob_value[i] = static_cast<char>(i % 256);
    }

    CHECK(mysql.insert(db_lob_type_entity{0, text_value, blob_value}) == 1);

    auto rows = mysql.query_s<db_lob_type_entity>("id=?", 1);
    REQUIRE(rows.size() == 1);
    CHECK(rows.front().long_text_col.value == text_value.value);
    REQUIRE(rows.front().long_blob_col.size() == blob_value.size());
    CHECK(std::memcmp(rows.front().long_blob_col.data(), blob_value.data(),
                      blob_value.size()) == 0);

    CHECK(mysql.truncate_table<db_lob_type_entity>());
    CHECK(mysql.query_s<db_lob_type_entity>("id=?", 1).empty());

    CHECK(mysql.drop_table<db_lob_type_entity>());
    CHECK(mysql.drop_table<db_lob_type_entity>());
    CHECK_FALSE(mysql.truncate_table<db_lob_type_entity>());
    CHECK(!mysql.get_last_error().empty());
  }
#endif
}

TEST_CASE("postgresql long text and long blob fields") {
#ifdef ORMPP_ENABLE_PG
  dbng<postgresql> postgres;
  if (postgres.connect(ip, username, password, db, 5)) {
    CHECK(postgres.drop_table<db_lob_type_entity>());
    REQUIRE(
        postgres.create_datatable<db_lob_type_entity>(ormpp_auto_key{"id"}));

    ormpp::long_text text_value;
    text_value.value.assign(70000, 'B');
    ormpp::long_blob blob_value;
    blob_value.resize(70000);
    for (size_t i = 0; i < blob_value.size(); ++i) {
      blob_value[i] = static_cast<char>(i % 256);
    }

    CHECK(postgres.insert(db_lob_type_entity{0, text_value, blob_value}) == 1);

    auto rows = postgres.query_s<db_lob_type_entity>(
        "select id,long_text_col,long_blob_col from db_lob_type_entity where "
        "id=$1;",
        1);
    REQUIRE(rows.size() == 1);
    CHECK(rows.front().long_text_col.value == text_value.value);
    REQUIRE(rows.front().long_blob_col.size() == blob_value.size());
    CHECK(std::memcmp(rows.front().long_blob_col.data(), blob_value.data(),
                      blob_value.size()) == 0);

    CHECK(postgres.truncate_table<db_lob_type_entity>());
    CHECK(postgres
              .query_s<db_lob_type_entity>("select * from "
                                           "db_lob_type_entity;")
              .empty());

    CHECK(postgres.drop_table<db_lob_type_entity>());
    CHECK(postgres.drop_table<db_lob_type_entity>());
    CHECK_FALSE(postgres.truncate_table<db_lob_type_entity>());
    CHECK(!postgres.get_last_error().empty());
  }
#endif
}

template <typename DB>
void check_db_lob_optional_round_trip(DB& database) {
  CHECK(database.template drop_table<db_lob_optional_entity>());
  REQUIRE(database.template create_datatable<db_lob_optional_entity>(
      ormpp_auto_key{"id"}));

  ormpp::long_blob payload;
  payload.assign({'\0', '\x01', '\xff', 'x'});
  CHECK(database.insert(db_lob_optional_entity{0, ormpp::long_text{"note"},
                                               std::nullopt}) == 1);
  CHECK(database.insert(db_lob_optional_entity{0, std::nullopt, payload}) == 1);

  auto rows = database.template query_s<db_lob_optional_entity>(
      "select id,note,payload from db_lob_optional_entity order by id;");
  REQUIRE(rows.size() == 2);
  REQUIRE(rows[0].note.has_value());
  CHECK(rows[0].note->value == "note");
  CHECK(!rows[0].payload.has_value());
  CHECK(!rows[1].note.has_value());
  REQUIRE(rows[1].payload.has_value());
  REQUIRE(rows[1].payload->size() == payload.size());
  CHECK(std::memcmp(rows[1].payload->data(), payload.data(), payload.size()) ==
        0);

  CHECK(database.template drop_table<db_lob_optional_entity>());
}

TEST_CASE("optional long text and long blob null round trip") {
  dbng<sqlite> sqlite;
  REQUIRE(sqlite.connect(":memory:"));
  check_db_lob_optional_round_trip(sqlite);
#ifdef ORMPP_ENABLE_MYSQL
  dbng<mysql> mysql;
  if (mysql.connect(ip, username, password, db)) {
    check_db_lob_optional_round_trip(mysql);
  }
#endif
#ifdef ORMPP_ENABLE_PG
  dbng<postgresql> postgres;
  if (postgres.connect(ip, username, password, db, 5)) {
    check_db_lob_optional_round_trip(postgres);
  }
#endif
}

TEST_CASE("drop and truncate table helpers") {
  dbng<sqlite> sqlite;
  REQUIRE(sqlite.connect(":memory:"));
  REQUIRE(sqlite.create_datatable<person>(ormpp_auto_key{"id"}));

  person item{"purecpp", 1, 0};
  CHECK(sqlite.insert(item) == 1);

  CHECK(sqlite.truncate_table<person>());
  CHECK(sqlite.select(ormpp::all).template from<person>().collect().empty());

  CHECK(sqlite.insert(item) == 1);
  CHECK(sqlite.drop_table<person>());
  CHECK(sqlite.drop_table<person>());
  CHECK_FALSE(sqlite.truncate_table<person>());
  CHECK(!sqlite.get_last_error().empty());
}

namespace test_ns {
struct message_clear {
  int64_t room_id;
  int64_t user_id;
  int64_t message_id;
  int64_t created_at;
  int64_t updated_at;
  static constexpr std::string_view get_alias_struct_name(message_clear *) {
    return "im_message_clear";
  }
};
REGISTER_CONFLICT_KEY(message_clear, room_id, user_id)
}  // namespace test_ns

TEST_CASE("test update with multiple conflict keys") {
#ifdef ORMPP_ENABLE_MYSQL
  using namespace test_ns;
  dbng<mysql> mysql;
  if (mysql.connect(ip, username, password, db)) {
    mysql.execute("drop table if exists im_message_clear");
    mysql.create_datatable<message_clear>();
    message_clear data = {1, 1, 0, 0, 0};
    mysql.insert(data);
    auto clear = mysql.query_s<message_clear>("room_id=? and user_id=?", 1, 1);
    if (clear.size() == 1) {
      clear.front().message_id = 2;
      clear.front().updated_at = 0;
      mysql.update(clear.front());

      clear = mysql.query_s<message_clear>("room_id=? and user_id=?", 1, 1);
      auto &t = clear.front();
      CHECK(t.message_id == 2);
    }
  }
#endif
}

// TEST_CASE(mysql performance){
//    dbng<mysql> mysql;
//
//    REQUIRE(mysql.connect(ip, username, password, db));
//    REQUIRE(mysql.execute("DROP TABLE IF EXISTS student"));
//
//    ormpp_auto_increment_key auto_key{"code"};
//    REQUIRE(mysql.create_datatable<student>(auto_key));
//
//    using namespace std::chrono;
//    auto m_begin = high_resolution_clock::now();
//    for (int i = 0; i < 10000; ++i) {
//        mysql.insert(student{i, "tom", 0, i, 1.5, "classroom1"});
//    }
//    auto s = duration_cast<duration<double>>(high_resolution_clock::now() -
//    m_begin).count(); std::cout<<s<<'\n';
//
//    m_begin = high_resolution_clock::now();
//    std::vector<student> v;
//    for (int i = 0; i < 10000; ++i) {
//        v.push_back(student{i, "tom", 0, i, 1.5, "classroom1"});
//    }
//    mysql.insert(v);
//    s = duration_cast<duration<double>>(high_resolution_clock::now() -
//    m_begin).count(); std::cout<<s<<'\n';
//
//    m_begin = high_resolution_clock::now();
//    for (int j = 0; j < 100; ++j) {
//        REQUIRE(!mysql.query_s<student>("limit 1000").empty());
//    }
//    s = duration_cast<duration<double>>(high_resolution_clock::now() -
//    m_begin).count(); std::cout<<s<<'\n';
//}

template <class T, size_t N>
constexpr size_t size(T (&)[N]) {
  return N;
}

struct test_optional {
  int id;
  std::optional<std::string> name;
  std::optional<int> age;
  std::optional<int> empty_;
};
REGISTER_AUTO_KEY(test_optional, id)

struct Person {
  std::string name;
  int age;
  int id;
};
REGISTER_AUTO_KEY(Person, id)

struct Append {
  int id;
  std::optional<std::string> name;
  std::optional<int> age;
  std::optional<int> empty;
};
REGISTER_AUTO_KEY(Append, id)

struct sub_optinal {
  std::optional<std::string> name;
  std::optional<int> age;
};

TEST_CASE("test client pool") {
#ifdef ORMPP_ENABLE_MYSQL
  auto &pool = connection_pool<dbng<mysql>>::instance();
  pool.init(4, ip, username, password, db, 5, 3306);
  size_t init_size = pool.size();
  CHECK(init_size == 4);
  {
    auto conn = pool.get();
    init_size = pool.size();
    CHECK(init_size == 3);
    auto conn2 = pool.get();
    init_size = pool.size();
    CHECK(init_size == 2);
    conn = nullptr;
    init_size = pool.size();
    CHECK(init_size == 3);
  }
  init_size = pool.size();
  CHECK(init_size == 4);
#endif
}

TEST_CASE("optional") {
#ifdef ORMPP_ENABLE_MYSQL
  dbng<mysql> mysql;
  if (mysql.connect(ip, username, password, db)) {
    mysql.execute("drop table if exists test_optional;");
    mysql.create_datatable<test_optional>(ormpp_auto_key{"id"});
    mysql.insert<test_optional>({0, "purecpp", 1});
    mysql.insert<test_optional>({0, "test", 2});
    {
      // param() means ?, collect(2) means bind parameters
      auto l0 = mysql.select(all)
                    .from<test_optional>()
                    .where(col(&test_optional::id).param())
                    .collect(2);
      auto l = mysql.select(all)
                   .from<test_optional>()
                   .where(col(&test_optional::name).param())
                   .collect(std::string("test"));
      CHECK(l0.size() == 1);
      CHECK(l.size() == 1);
      auto l1 =
          mysql.select(col(&test_optional::name), col(&test_optional::age))
              .from<test_optional>()
              .where(col(&test_optional::id).param())
              .collect<sub_optinal>(2);
      sub_optinal t = l1.front();
      CHECK(l1.size() == 1);
    }
    {
      auto l0 =
          mysql
              .select(col(&test_optional::id), count(col(&test_optional::name)),
                      col(&test_optional::name), sum(col(&test_optional::id)))
              .from<test_optional>()
              .group_by(col(&test_optional::id))
              .collect();
      CHECK(l0.size() == 2);
      auto l = mysql.select(sum(col(&test_optional::id)), count())
                   .from<test_optional>()
                   .group_by(col(&test_optional::id))
                   .collect();
      CHECK(l.size() == 2);
    }
    {
      auto l = mysql.select(all).from<test_optional>().collect();
      auto l1 = mysql.select(col(&test_optional::id), col(&test_optional::name))
                    .from<test_optional>()
                    .collect();
      CHECK(l.size() == 2);
      CHECK(l1.size() == 2);
    }
    {
      auto l = mysql.select(col(&test_optional::id), col(&test_optional::name))
                   .from<test_optional>()
                   .scalar();
      auto l1 = mysql.select(col(&test_optional::name), col(&test_optional::id))
                    .from<test_optional>()
                    .scalar();
      CHECK(l == 1);
      CHECK(l1 == "purecpp");
    }
    {
      auto l = mysql.select(count()).from<test_optional>().collect();
      auto l2 = mysql.select(count(col(&test_optional::id)))
                    .from<test_optional>()
                    .collect();
      auto l3 = mysql.select(count_distinct(col(&test_optional::id)))
                    .from<test_optional>()
                    .collect();
      CHECK(l == 2);
      CHECK(l2 == 2);
      CHECK(l3 == 2);

      auto l4 = mysql.select(sum(col(&test_optional::id)))
                    .from<test_optional>()
                    .collect();
      auto l5 = mysql.select(avg(col(&test_optional::id)))
                    .from<test_optional>()
                    .collect();
      auto l6 = mysql.select((min)(col(&test_optional::id)))
                    .from<test_optional>()
                    .collect();
      auto l7 = mysql.select((max)(col(&test_optional::id)))
                    .from<test_optional>()
                    .collect();
      auto l8 = mysql.select((min)(col(&test_optional::name)))
                    .from<test_optional>()
                    .collect();
      auto l9 = mysql.select((max)(col(&test_optional::name)))
                    .from<test_optional>()
                    .collect();
      CHECK(l4 == 3);
      CHECK(l5 == 1.5);
      CHECK(l6 == 1);
      CHECK(l7 == 2);
      CHECK(l8 == "purecpp");
      CHECK(l9 == "test");
    }
    {
      auto l =
          mysql.select(count(col(&test_optional::id)), col(&test_optional::id))
              .from<test_optional>()
              .group_by(col(&test_optional::id))
              .collect();
      auto l1 =
          mysql.select(sum(col(&test_optional::id)), col(&test_optional::id))
              .from<test_optional>()
              .group_by(col(&test_optional::id))
              .collect();
      auto l2 =
          mysql.select(sum(col(&test_optional::id)), col(&test_optional::id))
              .from<test_optional>()
              .group_by(col(&test_optional::id))
              .collect();
      auto l3 =
          mysql.select(sum(col(&test_optional::id)), col(&test_optional::id))
              .from<test_optional>()
              .where(col(&test_optional::id) > 0)
              .group_by(col(&test_optional::id))
              .collect();
      auto l4 =
          mysql.select(sum(col(&test_optional::id)), col(&test_optional::id))
              .from<test_optional>()
              .where(col(&test_optional::id) > 0)
              .group_by(col(&test_optional::id))
              .having(sum(col(&test_optional::age)) > 0 && count() > 0)
              .collect();
      CHECK(l.size() == 2);
      CHECK(l1.size() == 2);
      CHECK(l2.size() == 2);
      CHECK(l3.size() == 2);
      CHECK(l4.size() == 2);
    }
    auto l0 = mysql.select(all)
                  .from<test_optional>()
                  .where(col(&test_optional::id).in(1, 2))
                  .order_by(col(&test_optional::id).desc(),
                            col(&test_optional::name).desc())
                  .limit(token)
                  .offset(token)
                  .collect(5, 0);
    auto l1 = mysql.select(all)
                  .from<test_optional>()
                  .where(col(&test_optional::id).in(1, 2))
                  .order_by(col(&test_optional::id).desc())
                  .limit(5)
                  .offset(0)
                  .collect();
    auto ll1 = mysql.select(all)
                   .from<test_optional>()
                   .where(col(&test_optional::id).not_in(1, 2))
                   .collect();
    auto ll2 = mysql.select(all)
                   .from<test_optional>()
                   .where(col(&test_optional::id).null())
                   .collect();
    auto ll3 = mysql.select(all)
                   .from<test_optional>()
                   .where(col(&test_optional::name).not_null())
                   .collect();
    CHECK(ll1.size() == 0);
    CHECK(ll2.size() == 0);
    CHECK(ll3.size() == 2);

    auto l2 = mysql.select(all)
                  .from<test_optional>()
                  .where(col(&test_optional::name).in("test", "purecpp"))
                  .collect();
    CHECK(l0.size() == 2);
    CHECK(l1.size() == 2);
    CHECK(l2.size() == 2);

    auto l3 = mysql.select(all)
                  .from<test_optional>()
                  .where(col(&test_optional::id).between(1, 2))
                  .collect();

    auto l4 = mysql.select(all)
                  .from<test_optional>()
                  .where(col(&test_optional::name).between("purecpp", "test"))
                  .collect();
    auto l5 = mysql.select(all)
                  .from<test_optional>()
                  .where(col(&test_optional::name).like("pure%"))
                  .collect();
    CHECK(l3.size() == 2);
    CHECK(l4.size() == 2);
    CHECK(l5.size() == 1);
    auto list =
        mysql.select(all)
            .from<test_optional>()
            .where(col(&test_optional::id) == 1 || col(&test_optional::id) == 2)
            .collect();
    REQUIRE(list.size() == 2);
    auto list1 = mysql.select(all).from<test_optional>().collect();
    REQUIRE(list1.size() == 2);
    auto list2 = mysql.select(all)
                     .from<test_optional>()
                     .where(col(&test_optional::id) == 2)
                     .collect();
    REQUIRE(list2.size() == 1);
    auto list3 = mysql.select(all)
                     .from<test_optional>()
                     .where(col(&test_optional::name) == "test")
                     .collect();
    REQUIRE(list3.size() == 1);

    auto vec1 = mysql.query_s<test_optional>();
    REQUIRE(vec1.size() > 0);
    CHECK(vec1.front().age.value() == 1);
    CHECK(vec1.front().name.value() == "purecpp");
    CHECK(vec1.front().empty_.has_value() == false);
    auto vec2 = mysql.query_s<test_optional>("select * from test_optional;");
    REQUIRE(vec2.size() > 0);
    CHECK(vec2.front().age.value() == 1);
    CHECK(vec2.front().name.value() == "purecpp");
    CHECK(vec2.front().empty_.has_value() == false);

    auto vec3 = mysql.query_s<test_optional>();
    REQUIRE(vec3.size() > 0);
    CHECK(vec3.front().age.value() == 1);
    CHECK(vec3.front().name.value() == "purecpp");
    CHECK(vec3.front().empty_.has_value() == false);
    auto vec4 = mysql.query_s<test_optional>("select * from test_optional;");
    REQUIRE(vec4.size() > 0);
    CHECK(vec4.front().age.value() == 1);
    CHECK(vec4.front().name.value() == "purecpp");
    CHECK(vec4.front().empty_.has_value() == false);
  }
#endif
#ifdef ORMPP_ENABLE_PG
  dbng<postgresql> postgres;
  if (postgres.connect(ip, username, password, db)) {
    postgres.execute("drop table if exists test_optional;");
    postgres.create_datatable<test_optional>(ormpp_auto_key{"id"});
    postgres.insert<test_optional>({0, "purecpp", 1});
    postgres.insert<test_optional>({0, "test", 2});
    {
      // param() means ?, collect(2) means bind parameters
      auto l0 = postgres.select(all)
                    .from<test_optional>()
                    .where(col(&test_optional::id).param())
                    .collect(2);
      auto l = postgres.select(all)
                   .from<test_optional>()
                   .where(col(&test_optional::name).param())
                   .collect(std::string("test"));
      CHECK(l0.size() == 1);
      CHECK(l.size() == 1);
      auto l1 =
          postgres.select(col(&test_optional::name), col(&test_optional::age))
              .from<test_optional>()
              .where(col(&test_optional::id).param())
              .collect<sub_optinal>(2);
      sub_optinal t = l1.front();
      CHECK(l1.size() == 1);
    }
    {
      auto l0 =
          postgres
              .select(col(&test_optional::id), count(col(&test_optional::name)),
                      col(&test_optional::name), sum(col(&test_optional::id)))
              .from<test_optional>()
              .group_by(col(&test_optional::id))
              .collect();
      CHECK(l0.size() == 2);
      auto l = postgres.select(sum(col(&test_optional::id)), count())
                   .from<test_optional>()
                   .group_by(col(&test_optional::id))
                   .collect();
      CHECK(l.size() == 2);
    }
    {
      auto l = postgres.select(all).from<test_optional>().collect();
      auto l1 =
          postgres.select(col(&test_optional::id), col(&test_optional::name))
              .from<test_optional>()
              .collect();
      CHECK(l.size() == 2);
      CHECK(l1.size() == 2);
    }
    {
      auto l =
          postgres.select(col(&test_optional::id), col(&test_optional::name))
              .from<test_optional>()
              .scalar();
      auto l1 =
          postgres.select(col(&test_optional::name), col(&test_optional::id))
              .from<test_optional>()
              .scalar();
      CHECK(l == 1);
      CHECK(l1 == "purecpp");
    }
    {
      auto l = postgres.select(count()).from<test_optional>().collect();
      auto l2 = postgres.select(count(col(&test_optional::id)))
                    .from<test_optional>()
                    .collect();
      auto l3 = postgres.select(count_distinct(col(&test_optional::id)))
                    .from<test_optional>()
                    .collect();
      CHECK(l == 2);
      CHECK(l2 == 2);
      CHECK(l3 == 2);

      auto l4 = postgres.select(sum(col(&test_optional::id)))
                    .from<test_optional>()
                    .collect();
      auto l5 = postgres.select(avg(col(&test_optional::id)))
                    .from<test_optional>()
                    .collect();
      auto l6 = postgres.select((min)(col(&test_optional::id)))
                    .from<test_optional>()
                    .collect();
      auto l7 = postgres.select((max)(col(&test_optional::id)))
                    .from<test_optional>()
                    .collect();
      auto l8 = postgres.select((min)(col(&test_optional::name)))
                    .from<test_optional>()
                    .collect();
      auto l9 = postgres.select((max)(col(&test_optional::name)))
                    .from<test_optional>()
                    .collect();
      CHECK(l4 == 3);
      CHECK(l5 == 1.5);
      CHECK(l6 == 1);
      CHECK(l7 == 2);
      CHECK(l8 == "purecpp");
      CHECK(l9 == "test");
    }
    {
      auto l =
          postgres
              .select(count(col(&test_optional::id)), col(&test_optional::id))
              .from<test_optional>()
              .group_by(col(&test_optional::id))
              .collect();
      auto l1 =
          postgres.select(sum(col(&test_optional::id)), col(&test_optional::id))
              .from<test_optional>()
              .group_by(col(&test_optional::id))
              .collect();
      auto l2 =
          postgres.select(sum(col(&test_optional::id)), col(&test_optional::id))
              .from<test_optional>()
              .group_by(col(&test_optional::id))
              .collect();
      auto l3 =
          postgres.select(sum(col(&test_optional::id)), col(&test_optional::id))
              .from<test_optional>()
              .where(col(&test_optional::id) > 0)
              .group_by(col(&test_optional::id))
              .collect();
      auto l4 =
          postgres.select(sum(col(&test_optional::id)), col(&test_optional::id))
              .from<test_optional>()
              .where(col(&test_optional::id) > 0)
              .group_by(col(&test_optional::id))
              .having(sum(col(&test_optional::age)) > 0 && count() > 0)
              .collect();
      CHECK(l.size() == 2);
      CHECK(l1.size() == 2);
      CHECK(l2.size() == 2);
      CHECK(l3.size() == 2);
      CHECK(l4.size() == 2);
    }
    auto l0 = postgres.select(all)
                  .from<test_optional>()
                  .where(col(&test_optional::id).in(1, 2))
                  .order_by(col(&test_optional::id).desc(),
                            col(&test_optional::name).desc())
                  .limit(token)
                  .offset(token)
                  .collect(5, 0);
    auto l1 = postgres.select(all)
                  .from<test_optional>()
                  .where(col(&test_optional::id).in(1, 2))
                  .order_by(col(&test_optional::id).desc())
                  .limit(5)
                  .offset(0)
                  .collect();
    auto ll1 = postgres.select(all)
                   .from<test_optional>()
                   .where(col(&test_optional::id).not_in(1, 2))
                   .collect();
    auto ll2 = postgres.select(all)
                   .from<test_optional>()
                   .where(col(&test_optional::id).null())
                   .collect();
    auto ll3 = postgres.select(all)
                   .from<test_optional>()
                   .where(col(&test_optional::name).not_null())
                   .collect();
    CHECK(ll1.size() == 0);
    CHECK(ll2.size() == 0);
    CHECK(ll3.size() == 2);

    auto l2 = postgres.select(all)
                  .from<test_optional>()
                  .where(col(&test_optional::name).in("test", "purecpp"))
                  .collect();
    CHECK(l0.size() == 2);
    CHECK(l1.size() == 2);
    CHECK(l2.size() == 2);

    auto l3 = postgres.select(all)
                  .from<test_optional>()
                  .where(col(&test_optional::id).between(1, 2))
                  .collect();

    auto l4 = postgres.select(all)
                  .from<test_optional>()
                  .where(col(&test_optional::name).between("purecpp", "test"))
                  .collect();
    auto l5 = postgres.select(all)
                  .from<test_optional>()
                  .where(col(&test_optional::name).like("pure%"))
                  .collect();
    CHECK(l3.size() == 2);
    CHECK(l4.size() == 2);
    CHECK(l5.size() == 1);
    auto list =
        postgres.select(all)
            .from<test_optional>()
            .where(col(&test_optional::id) == 1 || col(&test_optional::id) == 2)
            .collect();
    REQUIRE(list.size() == 2);
    auto list1 = postgres.select(all).from<test_optional>().collect();
    REQUIRE(list1.size() == 2);
    auto list2 = postgres.select(all)
                     .from<test_optional>()
                     .where(col(&test_optional::id) == 2)
                     .collect();
    REQUIRE(list2.size() == 1);
    auto list3 = postgres.select(all)
                     .from<test_optional>()
                     .where(col(&test_optional::name) == "test")
                     .collect();
    REQUIRE(list3.size() == 1);

    auto vec1 = postgres.query_s<test_optional>();
    REQUIRE(vec1.size() > 0);
    CHECK(vec1.front().age.value() == 1);
    CHECK(vec1.front().name.value() == "purecpp");
    CHECK(vec1.front().empty_.has_value() == false);
    auto vec2 = postgres.query_s<test_optional>("select * from test_optional;");
    REQUIRE(vec2.size() > 0);
    CHECK(vec2.front().age.value() == 1);
    CHECK(vec2.front().name.value() == "purecpp");
    CHECK(vec2.front().empty_.has_value() == false);
  }
#endif
  dbng<sqlite> sqlite;
#ifdef SQLITE_HAS_CODEC
  if (sqlite.connect(db, password)) {
#else
  if (sqlite.connect(db)) {
#endif
    sqlite.execute("DROP TABLE IF EXISTS person");
    REQUIRE(sqlite.create_datatable<person>(ormpp_auto_key{"id"}));
    REQUIRE(sqlite.insert<person>({"encryption_test", 2}) == 1);

    sqlite.execute("drop table if exists test_optional;");
    sqlite.create_datatable<test_optional>(
        ormpp_auto_key{col_name(&test_optional::id)});
    sqlite.insert<test_optional>({0, "purecpp", 1});
    sqlite.insert<test_optional>({0, "test", 2});
    {
      // param() means ?, collect(2) means bind parameters
      auto l0 = sqlite.select(all)
                    .from<test_optional>()
                    .where(col(&test_optional::id).param())
                    .collect(2);
      auto l = sqlite.select(all)
                   .from<test_optional>()
                   .where(col(&test_optional::name).param())
                   .collect(std::string("test"));
      CHECK(l0.size() == 1);
      CHECK(l.size() == 1);
      auto l1 =
          sqlite.select(col(&test_optional::name), col(&test_optional::age))
              .from<test_optional>()
              .where(col(&test_optional::id).param() &&
                     col(&test_optional::name).param())
              .collect<sub_optinal>(2, std::string("test"));
      sub_optinal t = l1.front();
      CHECK(l1.size() == 1);
    }
    {
      auto l0 =
          sqlite
              .select(col(&test_optional::id), count(col(&test_optional::name)),
                      col(&test_optional::name), sum(col(&test_optional::id)))
              .from<test_optional>()
              .group_by(col(&test_optional::id))
              .collect();
      CHECK(l0.size() == 2);
      auto l = sqlite.select(sum(col(&test_optional::id)), count())
                   .from<test_optional>()
                   .group_by(col(&test_optional::id))
                   .collect();
      CHECK(l.size() == 2);
    }
    {
      auto l = sqlite.select(all).from<test_optional>().collect();
      auto l1 =
          sqlite.select(col(&test_optional::id), col(&test_optional::name))
              .from<test_optional>()
              .collect();
      CHECK(l.size() == 2);
      CHECK(l1.size() == 2);
    }
    {
      auto l = sqlite.select(col(&test_optional::id), col(&test_optional::name))
                   .from<test_optional>()
                   .scalar();
      auto l1 =
          sqlite.select(col(&test_optional::name), col(&test_optional::id))
              .from<test_optional>()
              .scalar();
      CHECK(l == 1);
      CHECK(l1 == "purecpp");
    }
    {
      auto l = sqlite.select(count()).from<test_optional>().collect();
      auto l2 = sqlite.select(count(col(&test_optional::id)))
                    .from<test_optional>()
                    .collect();
      auto l3 = sqlite.select(count_distinct(col(&test_optional::id)))
                    .from<test_optional>()
                    .collect();
      CHECK(l == 2);
      CHECK(l2 == 2);
      CHECK(l3 == 2);

      auto l4 = sqlite.select(sum(col(&test_optional::id)))
                    .from<test_optional>()
                    .collect();
      auto l5 = sqlite.select(avg(col(&test_optional::id)))
                    .from<test_optional>()
                    .collect();
      auto l6 = sqlite.select((min)(col(&test_optional::id)))
                    .from<test_optional>()
                    .collect();
      auto l7 = sqlite.select((max)(col(&test_optional::id)))
                    .from<test_optional>()
                    .collect();
      auto l8 = sqlite.select((min)(col(&test_optional::name)))
                    .from<test_optional>()
                    .collect();
      auto l9 = sqlite.select((max)(col(&test_optional::name)))
                    .from<test_optional>()
                    .collect();
      CHECK(l4 == 3);
      CHECK(l5 == 1.5);
      CHECK(l6 == 1);
      CHECK(l7 == 2);
      CHECK(l8 == "purecpp");
      CHECK(l9 == "test");
    }
    {
      auto l =
          sqlite.select(count(col(&test_optional::id)), col(&test_optional::id))
              .from<test_optional>()
              .group_by(col(&test_optional::id))
              .collect();
      auto l1 =
          sqlite.select(sum(col(&test_optional::id)), col(&test_optional::id))
              .from<test_optional>()
              .group_by(col(&test_optional::id))
              .collect();
      auto l2 =
          sqlite.select(sum(col(&test_optional::id)), col(&test_optional::id))
              .from<test_optional>()
              .group_by(col(&test_optional::id))
              .collect();
      auto l3 =
          sqlite.select(sum(col(&test_optional::id)), col(&test_optional::id))
              .from<test_optional>()
              .where(col(&test_optional::id) > 0)
              .group_by(col(&test_optional::id))
              .collect();
      auto l4 =
          sqlite.select(sum(col(&test_optional::age)), col(&test_optional::id))
              .from<test_optional>()
              .where(col(&test_optional::id) > 0)
              .group_by(col(&test_optional::id))
              .having(sum(col(&test_optional::age)) > 0 && count() > 0)
              .collect();
      CHECK(l.size() == 2);
      CHECK(l1.size() == 2);
      CHECK(l2.size() == 2);
      CHECK(l3.size() == 2);
      CHECK(l4.size() == 2);
    }
    {
      auto l =
          sqlite.select(col(&test_optional::name), col(&test_optional::age))
              .from<test_optional>()
              .collect();
      CHECK(l.size() == 2);
      auto l2 = sqlite.select(col(&test_optional::name), col(&person::name))
                    .from<test_optional>()
                    .inner_join(col(&test_optional::id), col(&person::id))
                    .where(col(&person::id) > 0 || col(&person::id) == 1)
                    .collect();
      CHECK(l2.size() == 1);

      auto all_join_rows =
          sqlite.select(all)
              .from<test_optional>()
              .inner_join(col(&test_optional::id), col(&person::id))
              .where(col(&test_optional::id) == 1)
              .collect();
      REQUIRE(all_join_rows.size() == 1);
      CHECK(all_join_rows.front().id == 1);

      auto grouped_all_rows = sqlite.select(all)
                                  .from<test_optional>()
                                  .group_by(col(&test_optional::id))
                                  .collect();
      CHECK(grouped_all_rows.size() == 2);

      auto limited_all_rows = sqlite.select(all)
                                  .from<test_optional>()
                                  .order_by(col(&test_optional::id).desc())
                                  .limit(1)
                                  .collect();
      REQUIRE(limited_all_rows.size() == 1);
      CHECK(limited_all_rows.front().id == 2);
      sqlite.execute("DROP TABLE IF EXISTS person");
    }
    auto l0 = sqlite.select(all)
                  .from<test_optional>()
                  .where(col(&test_optional::id).in(1, 2))
                  .order_by(col(&test_optional::id).desc(),
                            col(&test_optional::name).desc())
                  .limit(token)
                  .offset(token)
                  .collect(5, 0);
    auto l1 = sqlite.select(all)
                  .from<test_optional>()
                  .where(col(&test_optional::id).in(1, 2))
                  .order_by(col(&test_optional::id).desc(),
                            col(&test_optional::name).desc())
                  .limit(5)
                  .offset(0)
                  .collect();
    auto ll1 = sqlite.select(all)
                   .from<test_optional>()
                   .where(col(&test_optional::id).not_in(1, 2))
                   .collect();
    auto ll2 = sqlite.select(all)
                   .from<test_optional>()
                   .where(col(&test_optional::id).null())
                   .collect();
    auto ll3 = sqlite.select(all)
                   .from<test_optional>()
                   .where(col(&test_optional::name).not_null())
                   .collect();
    CHECK(ll1.size() == 0);
    CHECK(ll2.size() == 0);
    CHECK(ll3.size() == 2);

    auto l2 = sqlite.select(all)
                  .from<test_optional>()
                  .where(col(&test_optional::name).in("test", "purecpp"))
                  .collect();
    std::vector<int> ids_vector{1, 2};
    auto l2_vector = sqlite.select(all)
                         .from<test_optional>()
                         .where(col(&test_optional::id).in(ids_vector))
                         .collect();
    auto ids_from_sql = sqlite.select(col(&test_optional::id))
                            .from<test_optional>()
                            .where(col(&test_optional::name) == "test")
                            .collect();
    auto l2_from_sql = sqlite.select(all)
                           .from<test_optional>()
                           .where(col(&test_optional::id).in(ids_from_sql))
                           .collect();
    std::vector<int> empty_ids;
    auto empty_in = sqlite.select(all)
                        .from<test_optional>()
                        .where(col(&test_optional::id).in(empty_ids))
                        .collect();
    auto empty_not_in = sqlite.select(all)
                            .from<test_optional>()
                            .where(col(&test_optional::id).not_in(empty_ids))
                            .collect();
    CHECK(l0.size() == 2);
    CHECK(l1.size() == 2);
    CHECK(l2.size() == 2);
    CHECK(l2_vector.size() == 2);
    CHECK(l2_from_sql.size() == 1);
    CHECK(l2_from_sql.front().id == 2);
    CHECK(empty_in.empty());
    CHECK(empty_not_in.size() == 2);

    auto l3 = sqlite.select(all)
                  .from<test_optional>()
                  .where(col(&test_optional::id).between(1, 2))
                  .collect();

    auto l4 = sqlite.select(all)
                  .from<test_optional>()
                  .where(col(&test_optional::name).between("purecpp", "test"))
                  .collect();
    auto l5 = sqlite.select(all)
                  .from<test_optional>()
                  .where(col(&test_optional::name).like("pure%"))
                  .collect();
    CHECK(l3.size() == 2);
    CHECK(l4.size() == 2);
    CHECK(l5.size() == 1);
    auto list =
        sqlite.select(all)
            .from<test_optional>()
            .where(col(&test_optional::id) == 1 || col(&test_optional::id) == 2)
            .collect();
    REQUIRE(list.size() == 2);
    auto list1 = sqlite.select(all).from<test_optional>().collect();
    REQUIRE(list1.size() == 2);
    auto list2 = sqlite.select(all)
                     .from<test_optional>()
                     .where(col(&test_optional::id) == 2)
                     .collect();
    REQUIRE(list2.size() == 1);
    auto list3 = sqlite.select(all)
                     .from<test_optional>()
                     .where(col(&test_optional::name) == "test")
                     .collect();
    REQUIRE(list3.size() == 1);
    auto vec1 = sqlite.query_s<test_optional>();
    REQUIRE(vec1.size() > 0);
    CHECK(vec1.front().age.value() == 1);
    CHECK(vec1.front().name.value() == "purecpp");
    CHECK(vec1.front().empty_.has_value() == false);
    auto vec2 = sqlite.query_s<test_optional>("select * from test_optional;");
    REQUIRE(vec2.size() > 0);
    CHECK(vec2.front().age.value() == 1);
    CHECK(vec2.front().name.value() == "purecpp");
    CHECK(vec2.front().empty_.has_value() == false);
  }
}

TEST_CASE("like condition quotes and escapes string patterns") {
  std::string_view pattern = "pure%";
  CHECK(col(&test_optional::name).like(pattern).to_sql() ==
        "(test_optional.name like 'pure%')");
  CHECK(col(&test_optional::name).like("a'b%").to_sql() ==
        "(test_optional.name like 'a''b%')");
}

TEST_CASE("in condition accepts ranges") {
  std::vector<int> ids{1, 2, 3};
  CHECK(col(&test_optional::id).in(ids).to_sql() ==
        "(test_optional.id in(1,2,3))");

  std::array<int, 2> id_array{1, 2};
  CHECK(col(&test_optional::id).not_in(id_array).to_sql() ==
        "(test_optional.id not in(1,2))");

  std::vector<std::string> names{"test", "a'b"};
  CHECK(col(&test_optional::name).in(names).to_sql() ==
        "(test_optional.name in('test','a''b'))");

  std::vector<std::tuple<int>> id_rows{{1}, {2}};
  CHECK(col(&test_optional::id).in(id_rows).to_sql() ==
        "(test_optional.id in(1,2))");

  std::vector<int> empty_ids;
  CHECK(col(&test_optional::id).in(empty_ids).to_sql() == "(1=0)");
  CHECK(col(&test_optional::id).not_in(empty_ids).to_sql() == "(1=1)");
}

TEST_CASE("issue #269: sqlite select all with inner join") {
  dbng<sqlite> db;
  REQUIRE(db.connect("test_select_all_issue_269.db"));
  db.execute("DROP TABLE IF EXISTS Person");
  db.execute("DROP TABLE IF EXISTS Append");
  REQUIRE(db.create_datatable<Person>());
  REQUIRE(db.create_datatable<Append>());
  REQUIRE(db.insert<Person>({"purecpp", 18, 0}) == 1);
  REQUIRE(db.insert<Append>({0, "purecpp", 18, {}}) == 1);

  auto ret = db.select(ormpp::all)
                 .from<Append>()
                 .inner_join(ormpp::col(&Person::id), ormpp::col(&Append::id))
                 .where(ormpp::col(&Append::id) == 1)
                 .collect();

  REQUIRE(ret.size() == 1);
  CHECK(ret.front().id == 1);
  REQUIRE(ret.front().name.has_value());
  CHECK(ret.front().name.value() == "purecpp");

  db.execute("DROP TABLE IF EXISTS Person");
  db.execute("DROP TABLE IF EXISTS Append");
}

TEST_CASE("query condition containing select is not treated as full SQL") {
  CHECK(!contains_select("id in (select id from person)"));

  auto sql = generate_query_sql<person>(DBType::sqlite,
                                        "id in (select id from person)");
  CHECK(sql.find("select ") == 0);
  CHECK(sql.find("where 1=1 and  id in (select id from person)") !=
        std::string::npos);
}

TEST_CASE("postgresql placeholder replacement skips SQL literals") {
  CHECK(replace_postgresql_placeholders(
            "select * from person where name='a?b' and id=?") ==
        "select * from person where name='a?b' and id=$1");
  CHECK(replace_postgresql_placeholders(
            "select '?' as q, name from person where id=? limit ?  ") ==
        "select '?' as q, name from person where id=$1 limit $2  ");
}

/*
表别名, 聚合结果别名
*/
struct test_order {
  int id;
  std::string name;
};

TEST_CASE("random reflection order") {
#ifdef ORMPP_ENABLE_MYSQL
  dbng<mysql> mysql;
  if (mysql.connect(ip, username, password, db,
                    /*timeout_seconds=*/5, 3306)) {
    mysql.execute("drop table if exists test_order;");
    REQUIRE(mysql.execute(
        "create table if not exists `test_order` (id int, name text);"));
    int id = 666;
    std::string name = "hello";
    mysql.insert(test_order{id, name});
    auto vec = mysql.query_s<test_order>();
    REQUIRE(vec.size() > 0);
    CHECK(vec.front().id == id);
    CHECK(vec.front().name == name);
  }
#endif
}

struct custom_name {
  int id;
  std::string name;
  static constexpr std::string_view get_alias_struct_name(custom_name *) {
    return "test_order";
  }
};

TEST_CASE("custom name") {
#ifdef ORMPP_ENABLE_MYSQL
  dbng<mysql> mysql;
  if (mysql.connect(ip, username, password, db)) {
    auto vec1 = mysql.query_s<custom_name>();
    CHECK(vec1.size() > 0);
    auto vec2 = mysql.query_s<custom_name>("name='hello'");
    CHECK(vec2.size() > 0);
  }
#endif
}

struct dummy {
  int id;
  std::string name;
};

// TEST_CASE("mysql exist tb") {
//   dbng<mysql> mysql;
//   REQUIRE(mysql.connect(ip, username, password, db,
//                         /*timeout_seconds=*/5, 3306));
//   dummy d{0, "tom"};
//   dummy d1{0, "jerry"};
//   mysql.insert(d);
//   mysql.insert(d1);
//   auto v = mysql.query_s<dummy>("limit 1, 1");
//   std::cout << v.size() << "\n";
// }

// #ifdef ORMPP_ENABLE_MYSQL
// TEST_CASE("mysql pool") {
//	dbng<sqlite> sqlite;
//	sqlite.connect(db);
//	sqlite.create_datatable<test_tb>(ormpp_unique{{"name"}});
//	test_tb tb{ 1, "aa" };
//	sqlite.insert(tb);
//	auto vt = sqlite.query_s<test_tb>();
//	auto vt1 = sqlite.query_s<std::tuple<test_tb>>("select * from test_tb");
//    auto& pool = connection_pool<dbng<mysql>>::instance();
//    try {
//        pool.init(1, ip, username, password, db, 2);
//    }catch(const std::exception& e){
//        std::cout<<e.what()<<std::endl;
//        return;
//    }
//	auto con = pool.get();
//	auto v = con->query_s<std::tuple<test_tb>>("select * from test_tb");
//	con->create_datatable<test_tb>(ormpp_unique{{"name"}});
//    for (int i = 0; i < 10; ++i) {
//        auto conn = pool.get();
////        conn_guard guard(conn);
//        if(conn== nullptr){
//            std::cout<<"no available conneciton"<<std::endl;
//            break;
//        }
//
//        bool r = conn->create_datatable<person>();
//    }
// }
// #endif

// #ifdef ORMPP_ENABLE_PG
// TEST_CASE("postgres_pool") {
//   auto &pool = connection_pool<dbng<postgresql>>::instance();
//   try {
//     pool.init(3, ip, username, password, db, /*timeout_seconds=*/5, 5432);
//     pool.init(7, ip, username, password, db, /*timeout_seconds=*/5, 5432);
//   } catch (const std::exception &e) {
//     std::cout << e.what() << std::endl;
//     return;
//   }

//   auto conn1 = pool.get();
//   auto conn2 = pool.get();
//   auto conn3 = pool.get();

//   std::thread thd([conn2, &pool] {
//     std::this_thread::sleep_for(std::chrono::seconds(15));
//     pool.return_back(conn2);
//   });

//   auto conn4 = pool.get();  // 10s later, timeout
//   CHECK(conn4 == nullptr);
//   auto conn5 = pool.get();
//   CHECK(conn5 != nullptr);

//   thd.join();

//   for (int i = 0; i < 10; ++i) {
//     auto conn = pool.get();
//     // conn_guard guard(conn);
//     if (conn == nullptr) {
//       std::cout << "no available conneciton" << std::endl;
//       continue;
//     }

//     bool r = conn->create_datatable<person>();
//   }
// }
// #endif

TEST_CASE("ormpp cfg") {
  ormpp_cfg cfg{};
  bool ret = config_manager::from_file(cfg, "../cfg/ormpp.cfg");
  if (!ret) {
    return;
  }

#ifdef ORMPP_ENABLE_MYSQL
  auto &pool = connection_pool<dbng<mysql>>::instance();
  try {
    cfg.db_port = 3306;
    pool.init(cfg.db_conn_num, cfg.db_ip.data(), cfg.user_name.data(),
              cfg.pwd.data(), cfg.db_name.data(), cfg.timeout, cfg.db_port);
  } catch (const std::exception &e) {
    std::cout << e.what() << std::endl;
    return;
  }

  auto conn1 = pool.get();
  auto vec = conn1->query_s<student>();
  std::cout << vec.size() << std::endl;
#endif
}

TEST_CASE("connect") {
  int timeout = 5;

#ifdef ORMPP_ENABLE_PG
  dbng<postgresql> postgres;
  REQUIRE(postgres.connect(ip, username, password, db));
  REQUIRE(postgres.disconnect());
  REQUIRE(postgres.connect(ip, username, password, db, timeout));
#endif

#ifdef ORMPP_ENABLE_MYSQL
  dbng<mysql> mysql;
  REQUIRE(mysql.connect(ip, username, password, db));
  REQUIRE(mysql.disconnect());
  REQUIRE(mysql.connect(ip, username, password, db, timeout));
#endif

  dbng<sqlite> sqlite;
#ifdef SQLITE_HAS_CODEC
  REQUIRE(sqlite.connect(db, password));
#else
  REQUIRE(sqlite.connect(db));
#endif
  REQUIRE(sqlite.disconnect());
#ifdef SQLITE_HAS_CODEC
  REQUIRE(sqlite.connect(db, password));
#else
  REQUIRE(sqlite.connect(db));
#endif
}

TEST_CASE("sqlcipher false password connection") {
#if defined(ORMPP_ENABLE_SQLITE3) && defined(SQLITE_HAS_CODEC)
  dbng<sqlite> sqlite;
  // First connect with the correct password
  REQUIRE(sqlite.connect(db, password));

  // Create a test table and insert data
  sqlite.execute("DROP TABLE IF EXISTS person");
  REQUIRE(sqlite.create_datatable<person>(ormpp_auto_key{"id"}));
  REQUIRE(sqlite.insert<person>({"encryption_test", 100}) == 1);

  // Verify data was inserted correctly
  auto results = sqlite.query_s<person>();
  REQUIRE(results.size() == 1);
  CHECK(results[0].name == "encryption_test");

  // Disconnect database
  REQUIRE(sqlite.disconnect());

  // Try to connect with incorrect password
  const char *wrong_password = "wrong_password";
  CHECK(sqlite.connect(db, wrong_password) == false);

  // Connect again with correct password to verify database is still intact
  REQUIRE(sqlite.connect(db, password));
  results = sqlite.query_s<person>();
  REQUIRE(results.size() == 1);
  CHECK(results[0].name == "encryption_test");
#endif
}

TEST_CASE("sqlcipehr with username and password connection") {
#if defined(ORMPP_ENABLE_SQLITE3) && defined(SQLITE_HAS_CODEC)

  dbng<sqlite> sqlite;
  // First connect with the correct password
  REQUIRE(sqlite.connect(db, username, password));

  // Create a test table and insert data
  sqlite.execute("DROP TABLE IF EXISTS person");
  REQUIRE(sqlite.create_datatable<person>(ormpp_auto_key{"id"}));
  REQUIRE(sqlite.insert<person>({"encryption_test", 100}) == 1);

  // Verify data was inserted correctly
  auto results = sqlite.query_s<person>();
  REQUIRE(results.size() == 1);
  CHECK(results[0].name == "encryption_test");

  // Disconnect database
  REQUIRE(sqlite.disconnect());

  // Try to connect with incorrect password
  const char *wrong_password = "wrong_password";
  CHECK(sqlite.connect(db, username, wrong_password) == false);

  // Connect again with correct password to verify database is still intact
  REQUIRE(sqlite.connect(db, username, password));
  results = sqlite.query_s<person>();
  REQUIRE(results.size() == 1);
  CHECK(results[0].name == "encryption_test");
#endif
}

TEST_CASE("create table") {
  ormpp_key key{"id"};
  ormpp_not_null not_null{{"id", "age"}};
  ormpp_auto_key auto_key{"id"};

#ifdef ORMPP_ENABLE_PG
  dbng<postgresql> postgres;
  REQUIRE(postgres.connect(ip, username, password, db));
  REQUIRE(postgres.create_datatable<person>());
  REQUIRE(postgres.create_datatable<person>(key));
  REQUIRE(postgres.create_datatable<person>(not_null));
  REQUIRE(postgres.create_datatable<person>(key, not_null));
  REQUIRE(postgres.create_datatable<person>(not_null, key));
  REQUIRE(postgres.create_datatable<person>(auto_key));
  REQUIRE(postgres.create_datatable<person>(auto_key, not_null));
  REQUIRE(postgres.create_datatable<person>(not_null, auto_key));
#endif

  dbng<sqlite> sqlite;
#ifdef SQLITE_HAS_CODEC
  REQUIRE(sqlite.connect(db, password));
#else
  REQUIRE(sqlite.connect(db));
#endif
  REQUIRE(sqlite.create_datatable<person>());
  REQUIRE(sqlite.create_datatable<person>(key));
  REQUIRE(sqlite.create_datatable<person>(not_null));
  REQUIRE(sqlite.create_datatable<person>(key, not_null));
  REQUIRE(sqlite.create_datatable<person>(not_null, key));
  REQUIRE(sqlite.create_datatable<person>(auto_key));
  REQUIRE(sqlite.create_datatable<person>(auto_key, not_null));
  REQUIRE(sqlite.create_datatable<person>(not_null, auto_key));

#ifdef ORMPP_ENABLE_MYSQL
  dbng<mysql> mysql;
  REQUIRE(mysql.connect(ip, username, password, db));
  REQUIRE(mysql.create_datatable<person>());
  REQUIRE(mysql.create_datatable<person>(key));
  REQUIRE(mysql.create_datatable<person>(not_null));
  REQUIRE(mysql.create_datatable<person>(key, not_null));
  REQUIRE(mysql.create_datatable<person>(not_null, key));
  REQUIRE(mysql.create_datatable<person>(auto_key));
  REQUIRE(mysql.create_datatable<person>(auto_key, not_null));
  REQUIRE(mysql.create_datatable<person>(not_null, auto_key));
#endif
}

TEST_CASE("create mysql table with keyword field") {
  CHECK(quote_mysql_identifier("group") == "`group`");
  CHECK(quote_mysql_identifier("a`b") == "`a``b`");
  CHECK(quote_mysql_identifier("a``b") == "`a````b`");
  CHECK(quote_mysql_identifier("`a``b`") == "`a``b`");
  CHECK(quote_mysql_identifier("`a`b`") == "`a``b`");

  auto insert_sql =
      generate_insert_sql<mysql_keyword_material_index>(DBType::mysql, true);
  CHECK(insert_sql.find("`group`") != std::string::npos);
  auto select_sql =
      generate_query_sql<mysql_keyword_material_index>(DBType::mysql);
  CHECK(select_sql.find("`group`") != std::string::npos);
  auto sqlite_select_sql =
      generate_query_sql<mysql_keyword_material_index>(DBType::sqlite);
  CHECK(sqlite_select_sql.find("`group`") == std::string::npos);
  CHECK(generate_query_sql<mysql_keyword_material_index>(DBType::mysql)
            .find("`group`") != std::string::npos);
  auto update_sql =
      generate_update_sql<mysql_keyword_material_index,
                          &mysql_keyword_material_index::group>(DBType::mysql);
  CHECK(update_sql.find("`group`=?") != std::string::npos);
  CHECK(update_sql.find("`id`=?") != std::string::npos);

#ifdef ORMPP_ENABLE_MYSQL
  dbng<mysql> mysql;
  if (mysql.connect(ip, username, password, db)) {
    mysql.execute("drop table if exists mysql_keyword_material_index");
    REQUIRE(mysql.create_datatable<mysql_keyword_material_index>(
        ormpp_auto_key{"id"}, ormpp_unique{{"group", "MaterialNumber"}}));
    REQUIRE(mysql.insert<mysql_keyword_material_index>({0, "purecpp", 1, 42}) ==
            1);
    auto rows = mysql.query_s<mysql_keyword_material_index>("`group`=1");
    REQUIRE(rows.size() == 1);
    CHECK(rows.front().MaterialNumber == 42);
    rows.front().group = 2;
    REQUIRE(mysql.update_some<&mysql_keyword_material_index::group>(
                rows.front()) == 1);
    auto updated = mysql.query_s<mysql_keyword_material_index>("`group`=2");
    REQUIRE(updated.size() == 1);
    CHECK(updated.front().company == "purecpp");
  }
#endif
}

TEST_CASE("skip insert field") {
  auto mysql_sql =
      generate_insert_sql<insert_default_field>(DBType::mysql, true);
  CHECK(mysql_sql.find("`id`") == std::string::npos);
  CHECK(mysql_sql.find("`datetime`") == std::string::npos);
  CHECK(mysql_sql.find("`company`") != std::string::npos);
  CHECK(mysql_sql.find("values(?)") != std::string::npos);
  auto pg_sql =
      generate_insert_sql<insert_default_field>(DBType::postgresql, true);
  CHECK(pg_sql.find("datetime") == std::string::npos);
  CHECK(pg_sql.find("$1") != std::string::npos);
  CHECK(pg_sql.find("$2") == std::string::npos);
  CHECK(quote_postgresql_identifier("group") == "\"group\"");
  CHECK(quote_postgresql_identifier("a\"b") == "\"a\"\"b\"");

  dbng<sqlite> sqlite;
#ifdef SQLITE_HAS_CODEC
  REQUIRE(sqlite.connect(db, password));
#else
  REQUIRE(sqlite.connect(db));
#endif
  sqlite.execute("drop table if exists insert_default_field");
  REQUIRE(sqlite.execute(
      "create table insert_default_field(id integer primary key autoincrement, "
      "datetime text default 'db_default', company text)"));
  REQUIRE(sqlite.insert<insert_default_field>({0, "ignored", "purecpp"}) == 1);

  auto rows = sqlite.query_s<insert_default_field>("order by id");
  REQUIRE(rows.size() == 1);
  CHECK(rows[0].datetime == "db_default");
  CHECK(rows[0].company == "purecpp");
}

TEST_CASE("insert with only database default fields") {
  CHECK(generate_insert_sql<only_default_field>(DBType::mysql, true) ==
        "insert into only_default_field () values() ");
  CHECK(generate_insert_sql<only_default_field>(DBType::sqlite, true) ==
        "insert into only_default_field default values ");
  CHECK(generate_insert_sql<only_default_field>(DBType::postgresql, true) ==
        "insert into only_default_field default values ");

  dbng<sqlite> sqlite;
#ifdef SQLITE_HAS_CODEC
  REQUIRE(sqlite.connect(db, password));
#else
  REQUIRE(sqlite.connect(db));
#endif
  sqlite.execute("drop table if exists only_default_field");
  REQUIRE(sqlite.execute(
      "create table only_default_field(id integer primary key autoincrement, "
      "datetime text default 'db_default')"));
  REQUIRE(sqlite.insert(only_default_field{0, "ignored"}) == 1);
  auto rows = sqlite.query_s<only_default_field>();
  REQUIRE(rows.size() == 1);
  CHECK(rows.front().id > 0);
  CHECK(rows.front().datetime == "db_default");

#ifdef ORMPP_ENABLE_MYSQL
  dbng<mysql> mysql;
  if (mysql.connect(ip, username, password, db)) {
    mysql.execute("drop table if exists only_default_field");
    REQUIRE(mysql.execute(
        "create table only_default_field(id int auto_increment primary key, "
        "datetime varchar(20) default 'db_default')"));
    REQUIRE(mysql.insert(only_default_field{0, "ignored"}) == 1);
    auto mysql_rows = mysql.query_s<only_default_field>();
    REQUIRE(mysql_rows.size() == 1);
    CHECK(mysql_rows.front().datetime == "db_default");
  }
#endif
}

TEST_CASE("insert query") {
  ormpp_key key{col_name(&student::code)};
  ormpp_not_null not_null{{col_name(&student::code), col_name(&student::age)}};
  ormpp_auto_key auto_key{col_name(&student::code)};

  student s = {1, "tom", 0, 19, 1.5, "room2"};
  student s1 = {2, "jack", 1, 20, 2.5, "room3"};
  student s2 = {3, "mke", 2, 21, 3.5, "room4"};
  std::vector<student> v{s1, s2};

#ifdef ORMPP_ENABLE_MYSQL
  dbng<mysql> mysql;
  if (mysql.connect(ip, username, password, db)) {
    mysql.insert(person{"tom", 18});
    auto vec = mysql.query_s<person>("id<5");
    auto vec1 =
        mysql.select(all).from<person>().where(col(&person::id) < 5).collect();
    CHECK(vec.size() == vec1.size());
    CHECK(vec.front().name == vec1.front().name);
  }
#endif

#ifdef ORMPP_ENABLE_PG
  dbng<postgresql> postgres;
  if (postgres.connect(ip, username, password, db)) {
    postgres.insert(person{"tom", 18});
    auto vec = postgres.query_s<person>("id<5");
    auto vec1 = postgres.select(all)
                    .from<person>()
                    .where(col(&person::id) < 5)
                    .collect();
    CHECK(vec.size() == vec1.size());
    CHECK(vec.front().name == vec1.front().name);
  }
#endif

  dbng<sqlite> sqlite;
#ifdef SQLITE_HAS_CODEC
  if (sqlite.connect(db, password)) {
#else
  if (sqlite.connect(db)) {
#endif
    sqlite.insert(person{"tom", 18});
    auto vec = sqlite.query_s<person>("id<5");
    auto vec1 =
        sqlite.select(all).from<person>().where(col(&person::id) < 5).collect();
    CHECK(vec.size() == vec1.size());
    CHECK(vec.front().name == vec1.front().name);
  }

  // auto key
  {
#ifdef ORMPP_ENABLE_MYSQL
    {
      mysql.execute("drop table if exists student;");
      mysql.create_datatable<student>(auto_key, not_null);
      CHECK(mysql.insert(s) == 1);
      auto vec1 = mysql.query_s<student>();
      CHECK(vec1.size() == 1);
      CHECK(mysql.insert(v) == 2);
      auto vec2 = mysql.query_s<student>();
      CHECK(vec2.size() == 3);
      auto vec3 = mysql.query_s<student>("code<5");
      CHECK(vec3.size() == 3);
      auto vec4 = mysql.query_s<student>("limit 2");
      CHECK(vec4.size() == 2);
    }
#endif

#ifdef ORMPP_ENABLE_PG
    {
      postgres.execute("drop table if exists student;");
      postgres.create_datatable<student>(auto_key, not_null);
      CHECK(postgres.insert(s) == 1);
      auto vec1 = postgres.query_s<student>();
      CHECK(vec1.size() == 1);
      CHECK(postgres.insert(v) == 2);
      auto vec2 = postgres.query_s<student>();
      CHECK(vec2.size() == 3);
      auto vec3 = postgres.query(FID(student::code), "<", "5");
      CHECK(vec3.size() == 3);
      auto vec4 = postgres.query_s<student>("limit 2");
      CHECK(vec4.size() == 2);
    }
#endif

    {
      sqlite.execute("drop table if exists student;");
      sqlite.create_datatable<student>(auto_key, not_null);
      CHECK(sqlite.insert(s) == 1);
      auto vec1 = sqlite.query_s<student>();
      CHECK(vec1.size() == 1);
      CHECK(sqlite.insert(v) == 2);
      auto vec2 = sqlite.query_s<student>();
      CHECK(vec2.size() == 3);
      auto vec3 = sqlite.query_s<student>("code<5");
      CHECK(vec3.size() == 3);
      auto vec4 = sqlite.query_s<student>("limit 2");
      CHECK(vec4.size() == 2);
    }
  }

  // key
  {
#ifdef ORMPP_ENABLE_MYSQL
    {
      mysql.execute("drop table if exists student;");
      mysql.create_datatable<student>(key, not_null);
      CHECK(mysql.insert(s) == 1);
      auto vec = mysql.query_s<student>();
      CHECK(vec.size() == 1);
    }
#endif

#ifdef ORMPP_ENABLE_PG
    {
      postgres.execute("drop table if exists student;");
      postgres.create_datatable<student>(key, not_null);
      CHECK(postgres.insert(s) == 1);
      auto vec = postgres.query_s<student>();
      CHECK(vec.size() == 1);
    }
#endif

    {
      sqlite.execute("drop table if exists student;");
      sqlite.create_datatable<student>(key, not_null);
      CHECK(sqlite.insert(s) == 1);
      auto vec = sqlite.query_s<student>();
      CHECK(vec.size() == 1);
    }
  }
}

TEST_CASE("update replace") {
#ifdef ORMPP_ENABLE_MYSQL
  dbng<mysql> mysql;
  if (mysql.connect(ip, username, password, db)) {
    mysql.execute("drop table if exists person");
    mysql.create_datatable<person>(ormpp_auto_key{"id"});
    mysql.insert<person>({"purecpp", 100});
    auto vec = mysql.query_s<person>();
    CHECK(vec.size() == 1);
    vec.front().name = "update";
    vec.front().age = 200;
    mysql.update(vec.front());
    vec = mysql.query_s<person>();
    CHECK(vec.size() == 1);
    CHECK(vec.front().name == "update");
    CHECK(vec.front().age == 200);
    mysql.update<person>({"purecpp", 100, 1}, "id=1");
    vec = mysql.query_s<person>();
    CHECK(vec.size() == 1);
    CHECK(vec.front().name == "purecpp");
    CHECK(vec.front().age == 100);
    vec.front().name = "update";
    vec.front().age = 200;
    mysql.replace(vec.front());
    vec = mysql.query_s<person>();
    CHECK(vec.size() == 1);
    CHECK(vec.front().name == "update");
    CHECK(vec.front().age == 200);
  }
#endif
#ifdef ORMPP_ENABLE_PG
  dbng<postgresql> postgres;
  if (postgres.connect(ip, username, password, db)) {
    postgres.execute("drop table if exists person");
    postgres.create_datatable<person>(ormpp_auto_key{"id"});
    postgres.insert<person>({"purecpp", 100});
    auto vec = postgres.query_s<person>();
    CHECK(vec.size() == 1);
    vec.front().name = "update";
    vec.front().age = 200;
    postgres.update(vec.front());
    vec = postgres.query_s<person>();
    CHECK(vec.size() == 1);
    CHECK(vec.front().name == "update");
    CHECK(vec.front().age == 200);
    postgres.update<person>({"purecpp", 100, 1}, "id=1");
    vec = postgres.query_s<person>();
    CHECK(vec.size() == 1);
    CHECK(vec.front().name == "purecpp");
    CHECK(vec.front().age == 100);
    vec.front().name = "update";
    vec.front().age = 200;
    postgres.replace(vec.front());
    vec = postgres.query_s<person>();
    CHECK(vec.size() == 1);
    CHECK(vec.front().name == "update");
    CHECK(vec.front().age == 200);
    postgres.replace<person>({"purecpp", 100, 1}, "id");
    vec = postgres.query_s<person>();
    CHECK(vec.size() == 1);
    CHECK(vec.front().name == "purecpp");
    CHECK(vec.front().age == 100);
  }
#endif
  dbng<sqlite> sqlite;
#ifdef SQLITE_HAS_CODEC
  if (sqlite.connect(db, password)) {
#else
  if (sqlite.connect(db)) {
#endif
    sqlite.execute("drop table if exists person");
    sqlite.create_datatable<person>(ormpp_auto_key{"id"});
    sqlite.insert<person>({"purecpp", 100});
    auto vec = sqlite.query_s<person>();
    CHECK(vec.size() == 1);
    vec.front().name = "update";
    vec.front().age = 200;
    sqlite.update(vec.front());
    vec = sqlite.query_s<person>();
    CHECK(vec.size() == 1);
    CHECK(vec.front().name == "update");
    CHECK(vec.front().age == 200);
    sqlite.update<person>({"purecpp", 100, 1}, "id=1");
    vec = sqlite.query_s<person>();
    CHECK(vec.size() == 1);
    CHECK(vec.front().name == "purecpp");
    CHECK(vec.front().age == 100);
    vec.front().name = "update";
    vec.front().age = 200;
    sqlite.replace(vec.front());
    vec = sqlite.query_s<person>();
    CHECK(vec.size() == 1);
    CHECK(vec.front().name == "update");
    CHECK(vec.front().age == 200);
  }
}

TEST_CASE("update") {
  ormpp_key key{"code"};
  ormpp_not_null not_null{{"code", "age"}};
  ormpp_auto_key auto_key{"code"};

  student s = {1, "tom", 0, 19, 1.5, "room2"};
  student s1 = {2, "jack", 1, 20, 2.5, "room3"};
  student s2 = {3, "mke", 2, 21, 3.5, "room4"};
  std::vector<student> v{s, s1, s2};

#ifdef ORMPP_ENABLE_MYSQL
  dbng<mysql> mysql;
  if (mysql.connect(ip, username, password, db)) {
    mysql.execute("drop table if exists student;");
    mysql.create_datatable<student>(key, not_null);
    CHECK(mysql.insert(v) == 3);
    v[0].name = "test1";
    v[1].name = "test2";
    CHECK(mysql.update(v[0]) == 1);
    auto vec1 = mysql.query_s<student>();
    CHECK(mysql.update(v[1]) == 1);
    auto vec2 = mysql.query_s<student>();
  }
#endif

#ifdef ORMPP_ENABLE_PG
  dbng<postgresql> postgres;
  if (postgres.connect(ip, username, password, db)) {
    postgres.execute("drop table if exists student;");
    postgres.create_datatable<student>(key, not_null);
    CHECK(postgres.insert(v) == 3);
    v[0].name = "test1";
    v[1].name = "test2";
    CHECK(postgres.update(v[0]) == 1);
    auto vec1 = postgres.query_s<student>();
    CHECK(postgres.update(v[1]) == 1);
    auto vec2 = postgres.query_s<student>();
  }
#endif

  dbng<sqlite> sqlite;
#ifdef SQLITE_HAS_CODEC
  if (sqlite.connect(db, password)) {
#else
  if (sqlite.connect(db)) {
#endif
    sqlite.execute("drop table if exists student;");
    sqlite.create_datatable<student>(key);
    CHECK(sqlite.insert(v) == 3);
    v[0].name = "test1";
    v[1].name = "test2";
    CHECK(sqlite.update(v[0]) == 1);
    auto vec1 = sqlite.query_s<student>();
    CHECK(sqlite.update(v[1]) == 1);
    auto vec2 = sqlite.query_s<student>();
  }
}

TEST_CASE("multi update") {
  ormpp_key key{"code"};
  ormpp_not_null not_null{{"code", "age"}};
  ormpp_auto_key auto_key{"code"};

  student s = {1, "tom", 0, 19, 1.5, "room2"};
  student s1 = {2, "jack", 1, 20, 2.5, "room3"};
  student s2 = {3, "mike", 2, 21, 3.5, "room4"};
  std::vector<student> v{s, s1, s2};

#ifdef ORMPP_ENABLE_MYSQL
  dbng<mysql> mysql;
  if (mysql.connect(ip, username, password, db)) {
    mysql.execute("drop table if exists student");
    mysql.create_datatable<student>(auto_key, not_null);
    CHECK(mysql.insert(v) == 3);
    v[0].name = "test1";
    v[1].name = "test2";
    v[2].name = "test3";
    CHECK(mysql.update(v) == 3);
    auto vec = mysql.query_s<student>();
    CHECK(vec.size() == 3);
  }
#endif

#ifdef ORMPP_ENABLE_PG
  dbng<postgresql> postgres;
  if (postgres.connect(ip, username, password, db)) {
    postgres.execute("drop table if exists student");
    postgres.create_datatable<student>(auto_key, not_null);
    CHECK(postgres.insert(v) == 3);
    v[0].name = "test1";
    v[1].name = "test2";
    v[2].name = "test3";
    CHECK(postgres.update(v) == 3);
    auto vec = postgres.query_s<student>();
    CHECK(vec.size() == 3);
  }
#endif

  dbng<sqlite> sqlite;
#ifdef SQLITE_HAS_CODEC
  if (sqlite.connect(db, password)) {
#else
  if (sqlite.connect(db)) {
#endif
    sqlite.execute("drop table if exists student");
    sqlite.create_datatable<student>(auto_key, not_null);
    CHECK(sqlite.insert(v) == 3);
    v[0].name = "test1";
    v[1].name = "test2";
    v[2].name = "test3";
    CHECK(sqlite.update(v) == 3);
    auto vec = sqlite.query_s<student>();
    CHECK(vec.size() == 3);
  }
}

TEST_CASE("delete") {
  ormpp_key key{"code"};
  ormpp_not_null not_null{{"code", "age"}};
  ormpp_auto_key auto_key{"code"};

  student s = {1, "tom", 0, 19, 1.5, "room2"};
  student s1 = {2, "jack", 1, 20, 2.5, "room3"};
  student s2 = {3, "mike", 2, 21, 3.5, "room4"};
  std::vector<student> v{s, s1, s2};

#ifdef ORMPP_ENABLE_MYSQL
  dbng<mysql> mysql;
  if (mysql.connect(ip, username, password, db)) {
    mysql.execute("drop table if exists student;");
    mysql.create_datatable<student>(key, not_null);
    CHECK(mysql.insert(v) == 3);
    mysql.delete_records_s<student>("code=1");
    auto vec1 = mysql.query_s<student>();
    CHECK(vec1.size() == 2);
    mysql.delete_records_s<student>("");
    auto vec2 = mysql.query_s<student>();
    CHECK(vec2.size() == 0);
  }
#endif

#ifdef ORMPP_ENABLE_PG
  dbng<postgresql> postgres;
  if (postgres.connect(ip, username, password, db)) {
    postgres.execute("drop table if exists student;");
    postgres.create_datatable<student>(key, not_null);
    CHECK(postgres.insert(v) == 3);
    postgres.delete_records_s<student>("code=1");
    auto vec1 = postgres.query_s<student>();
    CHECK(vec1.size() == 2);
    postgres.delete_records_s<student>("");
    auto vec2 = postgres.query_s<student>();
    CHECK(vec2.size() == 0);
  }
#endif

  dbng<sqlite> sqlite;
#ifdef SQLITE_HAS_CODEC
  if (sqlite.connect(db, password)) {
#else
  if (sqlite.connect(db)) {
#endif
    sqlite.execute("drop table if exists student;");
    sqlite.create_datatable<student>(key);
    CHECK(sqlite.insert(v) == 3);
    REQUIRE(sqlite.delete_records_s<student>("code=1"));
    auto vec1 = sqlite.query_s<student>();
    CHECK(vec1.size() == 2);
    REQUIRE(sqlite.delete_records_s<student>(""));
    auto vec2 = sqlite.query_s<student>();
    CHECK(vec2.size() == 0);
  }
}

TEST_CASE("query") {
  ormpp_key key{"id"};
  simple s1 = {1, 2.5, 3, {"s1"}};
  simple s2 = {2, 3.5, 4, {"s2"}};
  simple s3 = {3, 4.5, 5, {"s3"}};
  std::vector<simple> v{s1, s2, s3};

#ifdef ORMPP_ENABLE_MYSQL
  dbng<mysql> mysql;
  if (mysql.connect(ip, username, password, db)) {
    mysql.execute("drop table if exists simple");
    mysql.create_datatable<simple>(key);
    CHECK(mysql.insert(v) == 3);
    auto vec1 = mysql.query_s<simple>();
    CHECK(vec1.size() == 3);
    auto vec2 = mysql.query_s<simple>("id=1");
    CHECK(vec2.size() == 1);
  }
#endif

#ifdef ORMPP_ENABLE_PG
  dbng<postgresql> postgres;
  if (postgres.connect(ip, username, password, db)) {
    postgres.execute("drop table if exists simple");
    postgres.create_datatable<simple>(key);
    CHECK(postgres.insert(v) == 3);
    auto vec1 = postgres.query_s<simple>();
    CHECK(vec1.size() == 3);
    auto vec2 = postgres.query_s<simple>("id=2");
    CHECK(vec2.size() == 1);
  }
#endif

  dbng<sqlite> sqlite;
#ifdef SQLITE_HAS_CODEC
  if (sqlite.connect(db, password)) {
#else
  if (sqlite.connect(db)) {
#endif
    sqlite.execute("drop table if exists simple");
    sqlite.create_datatable<simple>(key);
    CHECK(sqlite.insert(v) == 3);
    auto vec1 = sqlite.query_s<simple>();
    CHECK(vec1.size() == 3);
    auto vec2 = sqlite.query_s<simple>("id=3");
    CHECK(vec2.size() == 1);
  }
}

TEST_CASE("query some") {
  ormpp_key key{"code"};
  ormpp_not_null not_null{{"code", "age"}};
  ormpp_auto_key auto_key{"code"};

  student s = {1, "tom", 0, 19, 1.5, "room2"};
  student s1 = {2, "jack", 1, 20, 2.5, "room3"};
  student s2 = {3, "mike", 2, 21, 3.5, "room4"};
  std::vector<student> v{s, s1, s2};

#ifdef ORMPP_ENABLE_MYSQL
  dbng<mysql> mysql;
  if (mysql.connect(ip, username, password, db)) {
    mysql.execute("drop table if exists student;");
    mysql.create_datatable<student>(key, not_null);
    CHECK(mysql.insert(v) == 3);
    auto vec1 = mysql.query_s<std::tuple<int>>("select count(1) from student");
    CHECK(vec1.size() == 1);
    CHECK(std::get<0>(vec1[0]) == 3);
    auto vec2 = mysql.query_s<std::tuple<int, std::string, double>>(
        "select code, name, dm from student");
    CHECK(vec2.size() == 3);
  }
#endif

#ifdef ORMPP_ENABLE_PG
  dbng<postgresql> postgres;
  if (postgres.connect(ip, username, password, db)) {
    postgres.execute("drop table if exists student;");
    postgres.create_datatable<student>(key, not_null);
    CHECK(postgres.insert(v) == 3);
    auto vec1 =
        postgres.query_s<std::tuple<int>>("select count(1) from student");
    CHECK(vec1.size() == 1);
    CHECK(std::get<0>(vec1[0]) == 3);
    auto vec2 = postgres.query_s<std::tuple<int, std::string, double>>(
        "select code, name, dm from student");
    CHECK(vec2.size() == 3);
  }
#endif

  dbng<sqlite> sqlite;
#ifdef SQLITE_HAS_CODEC
  if (sqlite.connect(db, password)) {
#else
  if (sqlite.connect(db)) {
#endif
    sqlite.execute("drop table if exists student;");
    sqlite.create_datatable<student>(key);
    CHECK(sqlite.insert(v) == 3);
    auto vec1 = sqlite.query_s<std::tuple<int>>("select count(1) from student");
    CHECK(vec1.size() == 1);
    CHECK(std::get<0>(vec1[0]) == 3);
    auto vec2 = sqlite.query_s<std::tuple<int, std::string, double>>(
        "select code, name, dm from student");
    CHECK(vec2.size() == 3);
  }
}

TEST_CASE("query multi table") {
  ormpp_key key{"code"};
  ormpp_not_null not_null{{"code", "age"}};

  student s = {1, "tom", 0, 19, 1.5, "room2"};
  student s1 = {2, "jack", 1, 20, 2.5, "room3"};
  student s2 = {3, "mike", 2, 21, 3.5, "room4"};
  std::vector<student> v{s, s1, s2};

  ormpp_auto_key key1{"id"};
  ormpp_not_null not_null1{{"name", "age"}};

  person p = {"test1", 2, 1};
  person p1 = {"test2", 3, 2};
  person p2 = {"test3", 4, 3};
  std::vector<person> v1{p, p1, p2};

#ifdef ORMPP_ENABLE_MYSQL
  dbng<mysql> mysql;
  if (mysql.connect(ip, username, password, db)) {
    mysql.execute("drop table if exists student;");
    mysql.execute("drop table if exists person;");
    mysql.create_datatable<student>(key, not_null);
    mysql.create_datatable<person>(key1, not_null1);
    CHECK(mysql.insert(v) == 3);
    CHECK(mysql.insert(v1) == 3);
    auto vec1 = mysql.query_s<std::tuple<person, std::string, int>>(
        "select person.*, student.name, student.age from person, student"s);
    CHECK(vec1.size() == 9);
    auto vec2 = mysql.query_s<std::tuple<person, student>>(
        "select * from person, student"s);
    CHECK(vec2.size() == 9);
  }
#endif

#ifdef ORMPP_ENABLE_PG
  dbng<postgresql> postgres;
  if (postgres.connect(ip, username, password, db)) {
    postgres.execute("drop table if exists student;");
    postgres.execute("drop table if exists person;");
    postgres.create_datatable<student>(key, not_null);
    postgres.create_datatable<person>(key1, not_null1);
    CHECK(postgres.insert(v) == 3);
    CHECK(postgres.insert(v1) == 3);
    auto vec1 = postgres.query_s<std::tuple<int, std::string, double>>(
        "select person.*, student.name, student.age from person, student"s);
    CHECK(vec1.size() == 9);
    auto vec2 = postgres.query_s<std::tuple<person, student>>(
        "select * from person, student"s);
    CHECK(vec2.size() == 9);
  }
#endif

  dbng<sqlite> sqlite;
#ifdef SQLITE_HAS_CODEC
  if (sqlite.connect(db, password)) {
#else
  if (sqlite.connect(db)) {
#endif
    sqlite.execute("drop table if exists student;");
    sqlite.execute("drop table if exists person;");
    sqlite.create_datatable<student>(key, not_null);
    sqlite.create_datatable<person>(key1, not_null1);
    CHECK(sqlite.insert(v) == 3);
    CHECK(sqlite.insert(v1) == 3);
    auto vec1 = sqlite.query_s<std::tuple<int, std::string, double>>(
        "select person.*, student.name, student.age from person, student"s);
    CHECK(vec1.size() == 9);
    auto vec2 = sqlite.query_s<std::tuple<person, student>>(
        "select * from person, student"s);
    CHECK(vec2.size() == 9);
  }
}

TEST_CASE("transaction") {
  ormpp_key key{"code"};
  ormpp_not_null not_null{{"code", "age"}};

  student s = {1, "tom", 0, 19, 1.5, "room2"};
  student s1 = {2, "jack", 1, 20, 2.5, "room3"};
  student s2 = {3, "mike", 2, 21, 3.5, "room4"};
  std::vector<student> v{s, s1, s2};

#ifdef ORMPP_ENABLE_MYSQL
  dbng<mysql> mysql;
  if (mysql.connect(ip, username, password, db)) {
    mysql.execute("drop table if exists student;");
    mysql.create_datatable<student>(key, not_null);
    mysql.begin();
    for (int i = 0; i < 10; ++i) {
      student st = {i + 1, "tom", 0, 19, 1.5, "room2"};
      if (!mysql.insert(st)) {
        mysql.rollback();
        break;
      }
    }
    mysql.commit();
    auto vec = mysql.query_s<student>();
    CHECK(vec.size() == 10);
    CHECK(mysql.delete_records_s<student>() == 10);
    mysql.set_enable_transaction(false);
    mysql.begin();
    if (!mysql.insert(std::vector<student>{{1, "tom1", 0, 19, 1.5, "room1"},
                                           {2, "tom2", 0, 19, 1.5, "room2"}})) {
      mysql.rollback();
    }
    mysql.commit();
    vec = mysql.query_s<student>();
    CHECK(vec.size() == 2);
  }
#endif

#ifdef ORMPP_ENABLE_PG
  dbng<postgresql> postgres;
  if (postgres.connect(ip, username, password, db)) {
    postgres.execute("drop table if exists student;");
    postgres.create_datatable<student>(key, not_null);
    postgres.begin();
    for (int i = 0; i < 10; ++i) {
      student s = {i + 1, "tom", 0, 19, 1.5, "room2"};
      if (!postgres.insert(s)) {
        postgres.rollback();
        break;
      }
    }
    postgres.commit();
    auto vec = postgres.query_s<student>();
    CHECK(vec.size() == 10);
    CHECK(postgres.delete_records_s<student>() == 10);
    postgres.set_enable_transaction(false);
    postgres.begin();
    if (!postgres.insert(
            std::vector<student>{{1, "tom1", 0, 19, 1.5, "room1"},
                                 {2, "tom2", 0, 19, 1.5, "room2"}})) {
      postgres.rollback();
    }
    postgres.commit();
    vec = postgres.query_s<student>();
    CHECK(vec.size() == 2);
  }
#endif

  dbng<sqlite> sqlite;
#ifdef SQLITE_HAS_CODEC
  if (sqlite.connect(db, password)) {
#else
  if (sqlite.connect(db)) {
#endif
    sqlite.execute("drop table if exists student;");
    sqlite.create_datatable<student>(key);
    sqlite.begin();
    for (int i = 0; i < 10; ++i) {
      student st = {i + 1, "tom", 0, 19, 1.5, "room2"};
      if (!sqlite.insert(st)) {
        sqlite.rollback();
        break;
      }
    }
    sqlite.commit();
    auto vec = sqlite.query_s<student>();
    CHECK(vec.size() == 10);
    CHECK(sqlite.delete_records_s<student>() == 10);
    sqlite.set_enable_transaction(false);
    sqlite.begin();
    if (!sqlite.insert(
            std::vector<student>{{1, "tom1", 0, 19, 1.5, "room1"},
                                 {2, "tom2", 0, 19, 1.5, "room2"}})) {
      sqlite.rollback();
    }
    sqlite.commit();
    vec = sqlite.query_s<student>();
    CHECK(vec.size() == 2);
  }
}

struct log {
  template <typename... Args>
  bool before(Args... args) {
    std::cout << "log before" << std::endl;
    return true;
  }

  template <typename T, typename... Args>
  bool after(T t, Args... args) {
    std::cout << "log after" << std::endl;
    return true;
  }
};

struct validate {
  template <typename... Args>
  bool before(Args... args) {
    std::cout << "validate before" << std::endl;
    return true;
  }

  template <typename T, typename... Args>
  bool after(T t, Args... args) {
    std::cout << "validate after" << std::endl;
    return true;
  }
};

TEST_CASE("aop") {
  // dbng<mysql> mysql;
  // auto r = mysql.wraper_connect<log, validate>(ip, username, password,
  // db); REQUIRE(r);

  // r = mysql.wraper_execute("drop table if exists person");
  // REQUIRE(r);

  // r = mysql.wraper_execute<log>("drop table if exists person");
  // REQUIRE(r);

  // r = mysql.wraper_execute<validate>("drop table if exists person");
  // REQUIRE(r);

  // r = mysql.wraper_execute<validate, log>("drop table if exists person");
  // REQUIRE(r);
}

struct image {
  int id;
  ormpp::blob bin;
};

TEST_CASE("blob") {
#ifdef ORMPP_ENABLE_MYSQL
  dbng<mysql> mysql;
  if (mysql.connect(ip, username, password, db)) {
    mysql.execute("drop table if exists image");
    mysql.create_datatable<image>();
    auto data = "this is a test binary stream\0, and ?...";
    auto size = 40;
    image img{1};
    img.bin.assign(data, data + size);
    CHECK(mysql.insert(img) == 1);
    auto vec = mysql.query_s<image>("id=?", 1);
    CHECK(vec.size() == 1);
    CHECK(vec.front().bin.size() == size);
  }
#endif
#ifdef ORMPP_ENABLE_PG
  dbng<postgresql> postgres;
  if (postgres.connect(ip, username, password, db)) {
    postgres.execute("drop table if exists image");
    postgres.create_datatable<image>();
    auto data = "this is a test binary stream\0, and ?...";
    auto size = 40;
    image img{1};
    img.bin.assign(data, data + size);
    CHECK(postgres.insert(img) == 1);
    auto vec =
        postgres.query_s<image>("select id,bin from image where id=$1;", 1);
    CHECK(vec.size() == 1);
    REQUIRE(vec.front().bin.size() == size);
    CHECK(std::memcmp(vec.front().bin.data(), data, size) == 0);
  }
#endif
  dbng<sqlite> sqlite;
#ifdef SQLITE_HAS_CODEC
  if (sqlite.connect(db, password)) {
#else
  if (sqlite.connect(db)) {
#endif
    sqlite.execute("drop table if exists image");
    sqlite.create_datatable<image>();
    auto data = "this is a test binary stream\0, and ?...";
    auto size = 40;
    image img{1};
    img.bin.assign(data, data + size);
    CHECK(sqlite.insert(img) == 1);
    auto vec = sqlite.query_s<image>("id=?", 1);
    CHECK(vec.size() == 1);
    CHECK(vec.front().bin.size() == size);
  }
}

struct image_ex {
  int id;
  ormpp::blob bin;
  std::string time;
};

TEST_CASE("blob tuple") {
#ifdef ORMPP_ENABLE_MYSQL
  dbng<mysql> mysql;
  if (mysql.connect(ip, username, password, db)) {
    mysql.execute("drop table if exists image_ex");
    mysql.create_datatable<image_ex>();
    auto data = "this is a test binary stream\0, and ?...";
    auto size = 40;
    image_ex img_ex{1};
    img_ex.bin.assign(data, data + size);
    img_ex.time = "2023-03-29 13:55:00";
    CHECK(mysql.insert(img_ex) == 1);
    auto vec1 = mysql.query_s<image_ex>("id=?", 1);
    CHECK(vec1.size() == 1);
    CHECK(vec1.front().bin.size() == size);
    using image_t = std::tuple<image, std::string>;
    auto vec2 = mysql.query_s<image_t>(
        "select id,bin,time from image_ex where id=?;", 1);
    CHECK(vec2.size() == 1);
    auto &img = std::get<0>(vec2.front());
    auto &time = std::get<1>(vec2.front());
    CHECK(img.id == 1);
    CHECK(time == img_ex.time);
    CHECK(img.bin.size() == size);
  }
#endif
#ifdef ORMPP_ENABLE_PG
  dbng<postgresql> postgres;
  if (postgres.connect(ip, username, password, db)) {
    postgres.execute("drop table if exists image_ex");
    postgres.create_datatable<image_ex>();
    auto data = "this is a test binary stream\0, and ?...";
    auto size = 40;
    image_ex img_ex{1};
    img_ex.bin.assign(data, data + size);
    img_ex.time = "2023-03-29 13:55:00";
    CHECK(postgres.insert(img_ex) == 1);
    auto vec1 = postgres.query_s<image_ex>(
        "select id,bin,time from image_ex where id=$1;", 1);
    CHECK(vec1.size() == 1);
    REQUIRE(vec1.front().bin.size() == size);
    CHECK(std::memcmp(vec1.front().bin.data(), data, size) == 0);
    using image_t = std::tuple<image, std::string>;
    auto vec2 = postgres.query_s<image_t>(
        "select id,bin,time from image_ex where id=$1;", 1);
    CHECK(vec2.size() == 1);
    auto &img = std::get<0>(vec2.front());
    auto &time = std::get<1>(vec2.front());
    CHECK(img.id == 1);
    CHECK(time == img_ex.time);
    REQUIRE(img.bin.size() == size);
    CHECK(std::memcmp(img.bin.data(), data, size) == 0);
  }
#endif
  dbng<sqlite> sqlite;
#ifdef SQLITE_HAS_CODEC
  if (sqlite.connect(db, password)) {
#else
  if (sqlite.connect(db)) {
#endif
    sqlite.execute("drop table if exists image_ex");
    sqlite.create_datatable<image_ex>();
    auto data = "this is a test binary stream\0, and ?...";
    auto size = 40;
    image_ex img_ex{1};
    img_ex.bin.assign(data, data + size);
    img_ex.time = "2023-03-29 13:55:00";
    CHECK(sqlite.insert(img_ex) == 1);
    auto vec1 = sqlite.query_s<image_ex>("id=?", 1);
    CHECK(vec1.size() == 1);
    CHECK(vec1.front().bin.size() == size);
    using image_t = std::tuple<image, std::string>;
    auto vec2 = sqlite.query_s<image_t>(
        "select id,bin,time from image_ex where id=?;", 1);
    CHECK(vec2.size() == 1);
    auto &img = std::get<0>(vec2.front());
    auto &time = std::get<1>(vec2.front());
    CHECK(img.id == 1);
    CHECK(time == img_ex.time);
    CHECK(img.bin.size() == size);
  }
}

TEST_CASE("create table with unique") {
#ifdef ORMPP_ENABLE_MYSQL
  dbng<mysql> mysql;
  if (mysql.connect(ip, username, password, db)) {
    mysql.execute("drop table if exists person");
    mysql.create_datatable<person>(ormpp_auto_key{"id"}, ormpp_unique{{"age"}});
    mysql.insert<person>({"purecpp"});
    auto vec1 = mysql.query_s<person>("order by id");
    auto vec2 = mysql.query_s<person>("limit 1");
    CHECK(vec1.size() == 1);
    CHECK(vec2.size() == 1);
    mysql.insert<person>({"purecpp"});
    auto vec3 = mysql.query_s<person>();
    CHECK(vec3.size() == 1);
  }
#endif
#ifdef ORMPP_ENABLE_PG
  dbng<postgresql> postgres;
  if (postgres.connect(ip, username, password, db)) {
    postgres.execute("drop table if exists person");
    postgres.create_datatable<person>(ormpp_auto_key{"id"},
                                      ormpp_unique{{"name", "age"}});
    postgres.insert<person>({"purecpp"});
    auto vec1 = postgres.query_s<person>("order by id");
    auto vec2 = postgres.query_s<person>("limit 1");
    CHECK(vec1.size() == 1);
    CHECK(vec2.size() == 1);
    postgres.insert<person>({"purecpp"});
    auto vec3 = postgres.query_s<person>();
    CHECK(vec3.size() == 1);
  }
#endif
  dbng<sqlite> sqlite;
#ifdef SQLITE_HAS_CODEC
  if (sqlite.connect(db, password)) {
#else
  if (sqlite.connect(db)) {
#endif
    sqlite.execute("drop table if exists person");
    sqlite.create_datatable<person>(ormpp_auto_key{"id"},
                                    ormpp_unique{{"name", "age"}});
    sqlite.insert<person>({"purecpp"});
    auto vec1 = sqlite.query_s<person>("order by id");
    auto vec2 = sqlite.query_s<person>("limit 1");
    CHECK(vec1.size() == 1);
    CHECK(vec2.size() == 1);
    sqlite.insert<person>({"purecpp"});
    auto vec3 = sqlite.query_s<person>();
    CHECK(vec3.size() == 1);
  }
}

TEST_CASE("get insert id after insert") {
#ifdef ORMPP_ENABLE_MYSQL
  dbng<mysql> mysql;
  if (mysql.connect(ip, username, password, db)) {
    mysql.execute("drop table if exists person");
    mysql.create_datatable<person>(ormpp_auto_key{"id"});
    mysql.insert<person>({"purecpp"});
    mysql.insert<person>({"purecpp"});
    auto id = mysql.get_insert_id_after_insert<person>({"purecpp"});
    CHECK(id == 3);
    id = mysql.get_insert_id_after_insert<person>({{"purecpp"}, {"purecpp"}});
    CHECK(id == 5);
  }
#endif
#ifdef ORMPP_ENABLE_PG
  dbng<postgresql> postgres;
  if (postgres.connect(ip, username, password, db)) {
    postgres.execute("drop table if exists person");
    postgres.create_datatable<person>(ormpp_auto_key{"id"});
    postgres.insert<person>({"purecpp"});
    postgres.insert<person>({"purecpp"});
    auto id = postgres.get_insert_id_after_insert<person>({"purecpp"});
    CHECK(id == 3);
    id =
        postgres.get_insert_id_after_insert<person>({{"purecpp"}, {"purecpp"}});
    CHECK(id == 5);
  }
#endif
  dbng<sqlite> sqlite;
#ifdef SQLITE_HAS_CODEC
  if (sqlite.connect(db, password)) {
#else
  if (sqlite.connect(db)) {
#endif
    sqlite.execute("drop table if exists person");
    sqlite.create_datatable<person>(ormpp_auto_key{"id"});
    sqlite.insert<person>({"purecpp"});
    sqlite.insert<person>({"purecpp"});
    auto id = sqlite.get_insert_id_after_insert<person>({"purecpp"});
    CHECK(id == 3);
    id = sqlite.get_insert_id_after_insert<person>({{"purecpp"}, {"purecpp"}});
    CHECK(id == 5);
  }
}

TEST_CASE("query_s delete_records_s") {
#ifdef ORMPP_ENABLE_MYSQL
  dbng<mysql> mysql;
  if (mysql.connect(ip, username, password, db)) {
    mysql.execute("drop table if exists person");
    mysql.create_datatable<person>(ormpp_auto_key{"id"});
    mysql.insert<person>({"other"});
    mysql.insert<person>({"purecpp", 200});
    auto v_tp1 = mysql.query_s<std::tuple<person>>(
        "select * from person where name=?", "purecpp");
    auto v_tp2 = mysql.query_s<std::tuple<person>>(
        "select * from person where name=?", "purecpp' or '1=1");
    auto v_tp3 = mysql.query_s<std::tuple<person>>("select * from person");
    auto vec1 = mysql.query_s<person>();
    auto vec2 = mysql.query_s<person>("name=?", "purecpp");
    auto vec3 = mysql.query_s<person>("select * from person");
    auto vec4 = mysql.query_s<person>("name=?", std::string("purecpp"));
    auto vec5 = mysql.query_s<person>("name=? and age=?", "purecpp", 200);
    auto vec6 =
        mysql.query_s<person>("select * from person where name=?", "purecpp");
    auto vec7 = mysql.query_s<person>("name=?", "purecpp' or '1=1");
    CHECK(mysql.delete_records_s<person>("name=?", "purecpp' or '1=1") == 0);
    auto vec8 = mysql.query_s<person>();
    CHECK(mysql.delete_records_s<person>("name=?", "purecpp") == 1);
    auto vec9 = mysql.query_s<person>();
    CHECK(mysql.delete_records_s<person>() == 1);
    auto vec10 = mysql.query_s<person>();
    CHECK(vec1.front().name == "other");
    CHECK(vec1.back().name == "purecpp");
    CHECK(vec3.front().name == "other");
    CHECK(vec3.back().name == "purecpp");
    CHECK(std::get<0>(v_tp3.front()).name == "other");
    CHECK(std::get<0>(v_tp3.back()).name == "purecpp");
    CHECK(vec2.front().age == 200);
    CHECK(vec4.front().age == 200);
    CHECK(vec5.front().age == 200);
    CHECK(vec6.front().age == 200);
    CHECK(std::get<0>(v_tp1.front()).age == 200);
    CHECK(v_tp2.size() == 0);
    CHECK(vec7.size() == 0);
    CHECK(vec8.size() == 2);
    CHECK(vec9.size() == 1);
    CHECK(vec10.size() == 0);
  }
#endif
#ifdef ORMPP_ENABLE_PG
  dbng<postgresql> postgres;
  if (postgres.connect(ip, username, password, db)) {
    postgres.execute("drop table if exists person");
    postgres.create_datatable<person>(ormpp_auto_key{"id"});
    postgres.insert<person>({"other"});
    postgres.insert<person>({"purecpp", 200});
    auto v_tp1 = postgres.query_s<std::tuple<person>>(
        "select * from person where name=$1", "purecpp");
    auto v_tp2 = postgres.query_s<std::tuple<person>>(
        "select * from person where name=$1", "purecpp' or '1=1");
    auto v_tp3 = postgres.query_s<std::tuple<person>>("select * from person");
    auto vec1 = postgres.query_s<person>();
    auto vec2 = postgres.query_s<person>("name=$1", "purecpp");
    auto vec3 = postgres.query_s<person>("select * from person");
    auto vec4 = postgres.query_s<person>("name=$1", std::string("purecpp"));
    auto vec5 = postgres.query_s<person>("name=$1 and age=$2", "purecpp", 200);
    auto vec6 = postgres.query_s<person>("select * from person where name=$1",
                                         "purecpp");
    auto vec7 = postgres.query_s<person>("name=$1", "purecpp' or '1=1");
    CHECK(postgres.delete_records_s<person>("name=$1", "purecpp' or '1=1") ==
          0);
    auto vec8 = postgres.query_s<person>();
    CHECK(postgres.delete_records_s<person>("name=$1", "purecpp") == 1);
    auto vec9 = postgres.query_s<person>();
    CHECK(postgres.delete_records_s<person>() == 1);
    auto vec10 = postgres.query_s<person>();
    CHECK(vec1.front().name == "other");
    CHECK(vec1.back().name == "purecpp");
    CHECK(vec3.front().name == "other");
    CHECK(vec3.back().name == "purecpp");
    CHECK(std::get<0>(v_tp3.front()).name == "other");
    CHECK(std::get<0>(v_tp3.back()).name == "purecpp");
    CHECK(vec2.front().age == 200);
    CHECK(vec4.front().age == 200);
    CHECK(vec5.front().age == 200);
    CHECK(vec6.front().age == 200);
    CHECK(std::get<0>(v_tp1.front()).age == 200);
    CHECK(v_tp2.size() == 0);
    CHECK(vec7.size() == 0);
    CHECK(vec8.size() == 2);
    CHECK(vec9.size() == 1);
    CHECK(vec10.size() == 0);
  }
#endif
  dbng<sqlite> sqlite;
#ifdef SQLITE_HAS_CODEC
  if (sqlite.connect(db, password)) {
#else
  if (sqlite.connect(db)) {
#endif
    sqlite.execute("drop table if exists person");
    sqlite.create_datatable<person>(ormpp_auto_key{"id"});
    sqlite.insert<person>({"other"});
    sqlite.insert<person>({"purecpp", 200});
    auto v_tp1 = sqlite.query_s<std::tuple<person>>(
        "select * from person where name=?", "purecpp");
    auto v_tp2 = sqlite.query_s<std::tuple<person>>(
        "select * from person where name=?", "purecpp' or '1=1");
    auto v_tp3 = sqlite.query_s<std::tuple<person>>("select * from person");
    auto vec1 = sqlite.query_s<person>();
    auto vec2 = sqlite.query_s<person>("name=?", "purecpp");
    auto vec3 = sqlite.query_s<person>("select * from person");
    auto vec4 = sqlite.query_s<person>("name=?", std::string("purecpp"));
    auto vec5 = sqlite.query_s<person>("name=? and age=?", "purecpp", 200);
    auto vec6 =
        sqlite.query_s<person>("select * from person where name=?", "purecpp");
    auto vec11 =
        sqlite.query_s<person>("SELECT * FROM PERSON WHERE NAME=?", "purecpp");
    auto vec7 = sqlite.query_s<person>("name=?", "purecpp' or '1=1");
    CHECK(sqlite.delete_records_s<person>("name=?", "purecpp' or '1=1") == 0);
    auto vec8 = sqlite.query_s<person>();
    CHECK(sqlite.delete_records_s<person>("name=?", "purecpp") == 1);
    auto vec9 = sqlite.query_s<person>();
    CHECK(sqlite.delete_records_s<person>() == 1);
    auto vec10 = sqlite.query_s<person>();
    CHECK(vec1.front().name == "other");
    CHECK(vec1.back().name == "purecpp");
    CHECK(vec3.front().name == "other");
    CHECK(vec3.back().name == "purecpp");
    CHECK(std::get<0>(v_tp3.front()).name == "other");
    CHECK(std::get<0>(v_tp3.back()).name == "purecpp");
    CHECK(vec2.front().age == 200);
    CHECK(vec4.front().age == 200);
    CHECK(vec5.front().age == 200);
    CHECK(vec6.front().age == 200);
    CHECK(std::get<0>(v_tp1.front()).age == 200);
    CHECK(v_tp2.size() == 0);
    CHECK(vec7.size() == 0);
    CHECK(vec8.size() == 2);
    CHECK(vec9.size() == 1);
    CHECK(vec10.size() == 0);
    CHECK(vec11.front().age == 200);
  }
}

struct tuple_optional_t {
  int id;
  std::optional<std::string> name;
  std::optional<int> age;
};
REGISTER_AUTO_KEY(tuple_optional_t, id)

TEST_CASE("query tuple_optional_t") {
#ifdef ORMPP_ENABLE_MYSQL
  dbng<mysql> mysql;
  if (mysql.connect(ip, username, password, db)) {
    mysql.execute("drop table if exists tuple_optional_t");
    mysql.create_datatable<tuple_optional_t>(ormpp_auto_key{"id"});
    mysql.insert<tuple_optional_t>({0, "purecpp", 6});
    mysql.insert<tuple_optional_t>({0, std::nullopt});
    auto vec =
        mysql.query_s<std::tuple<tuple_optional_t, std::optional<std::string>,
                                 std::optional<int>>>(
            "select id,name,age,name,age from tuple_optional_t;");
    CHECK(vec.size() == 2);
    auto tp1 = vec.front();
    auto tp2 = vec.back();
    auto p1 = std::get<0>(tp1);
    auto p2 = std::get<0>(tp2);
    auto n1 = std::get<1>(tp1);
    auto n2 = std::get<1>(tp2);
    auto a1 = std::get<2>(tp1);
    auto a2 = std::get<2>(tp2);
    CHECK(p1.name.value() == "purecpp");
    CHECK(p1.age.value() == 6);
    CHECK(p2.name.has_value() == false);
    CHECK(p2.age.has_value() == false);
    CHECK(n1.value() == "purecpp");
    CHECK(n2.has_value() == false);
    CHECK(a1.value() == 6);
    CHECK(a2.has_value() == false);
  }
#endif
#ifdef ORMPP_ENABLE_PG
  dbng<postgresql> postgres;
  if (postgres.connect(ip, username, password, db)) {
    postgres.execute("drop table if exists tuple_optional_t");
    postgres.create_datatable<tuple_optional_t>(ormpp_auto_key{"id"});
    postgres.insert<tuple_optional_t>({0, "purecpp", 6});
    postgres.insert<tuple_optional_t>({0, std::nullopt});
    auto vec = postgres.query_s<std::tuple<
        tuple_optional_t, std::optional<std::string>, std::optional<int>>>(
        "select id,name,age,name,age from tuple_optional_t;");
    CHECK(vec.size() == 2);
    auto tp1 = vec.front();
    auto tp2 = vec.back();
    auto p1 = std::get<0>(tp1);
    auto p2 = std::get<0>(tp2);
    auto n1 = std::get<1>(tp1);
    auto n2 = std::get<1>(tp2);
    auto a1 = std::get<2>(tp1);
    auto a2 = std::get<2>(tp2);
    CHECK(p1.name.value() == "purecpp");
    CHECK(p1.age.value() == 6);
    CHECK(p2.name.has_value() == false);
    CHECK(p2.age.has_value() == false);
    CHECK(n1.value() == "purecpp");
    CHECK(n2.has_value() == false);
    CHECK(a1.value() == 6);
    CHECK(a2.has_value() == false);
  }
#endif
  dbng<sqlite> sqlite;
#ifdef SQLITE_HAS_CODEC
  if (sqlite.connect(db, password)) {
#else
  if (sqlite.connect(db)) {
#endif
    sqlite.execute("drop table if exists tuple_optional_t");
    sqlite.create_datatable<tuple_optional_t>(ormpp_auto_key{"id"});
    sqlite.insert(tuple_optional_t{0, "purecpp", 6});
    sqlite.insert<tuple_optional_t>({0, std::nullopt});
    auto vec =
        sqlite.query_s<std::tuple<tuple_optional_t, std::optional<std::string>,
                                  std::optional<int>>>(
            "select id,name,age,name,age from tuple_optional_t;");
    CHECK(vec.size() == 2);
    auto tp1 = vec.front();
    auto tp2 = vec.back();
    auto p1 = std::get<0>(tp1);
    auto p2 = std::get<0>(tp2);
    auto n1 = std::get<1>(tp1);
    auto n2 = std::get<1>(tp2);
    auto a1 = std::get<2>(tp1);
    auto a2 = std::get<2>(tp2);
    CHECK(p1.name.value() == "purecpp");
    CHECK(p1.age.value() == 6);
    CHECK(p2.name.has_value() == false);
    CHECK(p2.age.has_value() == false);
    CHECK(n1.value() == "purecpp");
    CHECK(n2.has_value() == false);
    CHECK(a1.value() == 6);
    CHECK(a2.has_value() == false);
  }
}

enum class Color { BLUE = 10, RED = 15 };
enum Fruit { APPLE, BANANA };

struct test_enum_t {
  Color color;
  Fruit fruit;
  int id;
};
REGISTER_AUTO_KEY(test_enum_t, id)

TEST_CASE("test enum") {
#ifdef ORMPP_ENABLE_MYSQL
  dbng<mysql> mysql;
  if (mysql.connect(ip, username, password, db)) {
    mysql.execute("drop table if exists test_enum_t");
    mysql.create_datatable<test_enum_t>(ormpp_auto_key{"id"});
    mysql.insert<test_enum_t>({Color::BLUE});
    auto vec = mysql.query_s<test_enum_t>();
    CHECK(vec.size() == 1);
    CHECK(vec.front().color == Color::BLUE);
    CHECK(vec.front().fruit == APPLE);
    vec.front().color = Color::RED;
    vec.front().fruit = BANANA;
    mysql.update(vec.front());
    vec = mysql.query_s<test_enum_t>();
    CHECK(vec.size() == 1);
    CHECK(vec.front().color == Color::RED);
    CHECK(vec.front().fruit == BANANA);
    mysql.update<test_enum_t>({Color::BLUE, APPLE, 1}, "id=1");
    vec = mysql.query_s<test_enum_t>();
    CHECK(vec.size() == 1);
    CHECK(vec.front().color == Color::BLUE);
    CHECK(vec.front().fruit == APPLE);
    vec.front().color = Color::RED;
    vec.front().fruit = BANANA;
    mysql.replace(vec.front());
    vec = mysql.query_s<test_enum_t>();
    CHECK(vec.size() == 1);
    CHECK(vec.front().color == Color::RED);
    CHECK(vec.front().fruit == BANANA);
    mysql.delete_records_s<test_enum_t>();
    vec = mysql.query_s<test_enum_t>();
    CHECK(vec.size() == 0);
  }
#endif
#ifdef ORMPP_ENABLE_PG
  dbng<postgresql> postgres;
  if (postgres.connect(ip, username, password, db)) {
    postgres.execute("drop table if exists test_enum_t");
    postgres.create_datatable<test_enum_t>(ormpp_auto_key{"id"});
    postgres.insert<test_enum_t>({Color::BLUE});
    auto vec = postgres.query_s<test_enum_t>();
    CHECK(vec.size() == 1);
    CHECK(vec.front().color == Color::BLUE);
    CHECK(vec.front().fruit == APPLE);
    vec.front().color = Color::RED;
    vec.front().fruit = BANANA;
    postgres.update(vec.front());
    vec = postgres.query_s<test_enum_t>();
    CHECK(vec.size() == 1);
    CHECK(vec.front().color == Color::RED);
    CHECK(vec.front().fruit == BANANA);
    postgres.update<test_enum_t>({Color::BLUE, APPLE, 1}, "id=1");
    vec = postgres.query_s<test_enum_t>();
    CHECK(vec.size() == 1);
    CHECK(vec.front().color == Color::BLUE);
    CHECK(vec.front().fruit == APPLE);
    vec.front().color = Color::RED;
    vec.front().fruit = BANANA;
    postgres.replace(vec.front());
    vec = postgres.query_s<test_enum_t>();
    CHECK(vec.size() == 1);
    CHECK(vec.front().color == Color::RED);
    CHECK(vec.front().fruit == BANANA);
    postgres.delete_records_s<test_enum_t>();
    vec = postgres.query_s<test_enum_t>();
    CHECK(vec.size() == 0);
  }
#endif
  dbng<sqlite> sqlite;
#ifdef SQLITE_HAS_CODEC
  if (sqlite.connect(db, password)) {
#else
  if (sqlite.connect(db)) {
#endif
    sqlite.execute("drop table if exists test_enum_t");
    sqlite.create_datatable<test_enum_t>(ormpp_auto_key{"id"});
    sqlite.insert<test_enum_t>({Color::BLUE});
    auto vec = sqlite.query_s<test_enum_t>();
    CHECK(vec.size() == 1);
    CHECK(vec.front().color == Color::BLUE);
    CHECK(vec.front().fruit == APPLE);
    vec.front().color = Color::RED;
    vec.front().fruit = BANANA;
    sqlite.update(vec.front());
    vec = sqlite.query_s<test_enum_t>();
    CHECK(vec.size() == 1);
    CHECK(vec.front().color == Color::RED);
    CHECK(vec.front().fruit == BANANA);
    sqlite.update<test_enum_t>({Color::BLUE, APPLE, 1}, "id=1");
    vec = sqlite.query_s<test_enum_t>();
    CHECK(vec.size() == 1);
    CHECK(vec.front().color == Color::BLUE);
    CHECK(vec.front().fruit == APPLE);
    vec.front().color = Color::RED;
    vec.front().fruit = BANANA;
    sqlite.replace(vec.front());
    vec = sqlite.query_s<test_enum_t>();
    CHECK(vec.size() == 1);
    CHECK(vec.front().color == Color::RED);
    CHECK(vec.front().fruit == BANANA);
    sqlite.delete_records_s<test_enum_t>();
    vec = sqlite.query_s<test_enum_t>();
    CHECK(vec.size() == 0);
  }
}

struct test_enum_with_name_t {
  int id;
  Color color;
  Fruit fruit;
  static constexpr std::string_view get_alias_struct_name(
      test_enum_with_name_t *) {
    return "test_enum";
  }
};
REGISTER_AUTO_KEY(test_enum_with_name_t, id)

TEST_CASE("test enum with custom name") {
#ifdef ORMPP_ENABLE_MYSQL
  dbng<mysql> mysql;
  if (mysql.connect(ip, username, password, db)) {
    mysql.execute("drop table if exists test_enum");
    mysql.create_datatable<test_enum_with_name_t>(ormpp_auto_key{"id"});
    mysql.insert<test_enum_with_name_t>({0, Color::BLUE});
    auto vec = mysql.query_s<test_enum_with_name_t>();
    CHECK(vec.size() == 1);
    CHECK(vec.front().color == Color::BLUE);
    CHECK(vec.front().fruit == APPLE);
    vec.front().color = Color::RED;
    vec.front().fruit = BANANA;
    mysql.update(vec.front());
    vec = mysql.query_s<test_enum_with_name_t>();
    CHECK(vec.size() == 1);
    CHECK(vec.front().color == Color::RED);
    CHECK(vec.front().fruit == BANANA);
    mysql.update<test_enum_with_name_t>({1, Color::BLUE, APPLE});
    vec = mysql.query_s<test_enum_with_name_t>();
    CHECK(vec.size() == 1);
    CHECK(vec.front().color == Color::BLUE);
    CHECK(vec.front().fruit == APPLE);
    vec.front().color = Color::RED;
    vec.front().fruit = BANANA;
    mysql.replace(vec.front());
    vec = mysql.query_s<test_enum_with_name_t>();
    CHECK(vec.size() == 1);
    CHECK(vec.front().color == Color::RED);
    CHECK(vec.front().fruit == BANANA);
    mysql.delete_records_s<test_enum_with_name_t>();
    vec = mysql.query_s<test_enum_with_name_t>();
    CHECK(vec.size() == 0);
  }
#endif
#ifdef ORMPP_ENABLE_PG
  dbng<postgresql> postgres;
  if (postgres.connect(ip, username, password, db)) {
    postgres.execute("drop table if exists test_enum");
    postgres.create_datatable<test_enum_with_name_t>(ormpp_auto_key{"id"});
    postgres.insert<test_enum_with_name_t>({0, Color::BLUE});
    auto vec = postgres.query_s<test_enum_with_name_t>();
    CHECK(vec.size() == 1);
    CHECK(vec.front().color == Color::BLUE);
    CHECK(vec.front().fruit == APPLE);
    vec.front().color = Color::RED;
    vec.front().fruit = BANANA;
    postgres.update(vec.front());
    vec = postgres.query_s<test_enum_with_name_t>();
    CHECK(vec.size() == 1);
    CHECK(vec.front().color == Color::RED);
    CHECK(vec.front().fruit == BANANA);
    postgres.update<test_enum_with_name_t>({1, Color::BLUE, APPLE});
    vec = postgres.query_s<test_enum_with_name_t>();
    CHECK(vec.size() == 1);
    CHECK(vec.front().color == Color::BLUE);
    CHECK(vec.front().fruit == APPLE);
    vec.front().color = Color::RED;
    vec.front().fruit = BANANA;
    postgres.replace(vec.front());
    vec = postgres.query_s<test_enum_with_name_t>();
    CHECK(vec.size() == 1);
    CHECK(vec.front().color == Color::RED);
    CHECK(vec.front().fruit == BANANA);
    postgres.delete_records_s<test_enum_with_name_t>();
    vec = postgres.query_s<test_enum_with_name_t>();
    CHECK(vec.size() == 0);
  }
#endif
  dbng<sqlite> sqlite;
#ifdef SQLITE_HAS_CODEC
  if (sqlite.connect(db, password)) {
#else
  if (sqlite.connect(db)) {
#endif
    sqlite.execute("drop table if exists test_enum");
    sqlite.create_datatable<test_enum_with_name_t>(ormpp_auto_key{"id"});
    sqlite.insert<test_enum_with_name_t>({0, Color::BLUE});
    auto vec = sqlite.query_s<test_enum_with_name_t>();
    CHECK(vec.size() == 1);
    CHECK(vec.front().color == Color::BLUE);
    CHECK(vec.front().fruit == APPLE);
    vec.front().color = Color::RED;
    vec.front().fruit = BANANA;
    sqlite.update(vec.front());
    vec = sqlite.query_s<test_enum_with_name_t>();
    CHECK(vec.size() == 1);
    CHECK(vec.front().color == Color::RED);
    CHECK(vec.front().fruit == BANANA);
    sqlite.update<test_enum_with_name_t>({1, Color::BLUE, APPLE});
    vec = sqlite.query_s<test_enum_with_name_t>();
    CHECK(vec.size() == 1);
    CHECK(vec.front().color == Color::BLUE);
    CHECK(vec.front().fruit == APPLE);
    vec.front().color = Color::RED;
    vec.front().fruit = BANANA;
    sqlite.replace(vec.front());
    vec = sqlite.query_s<test_enum_with_name_t>();
    CHECK(vec.size() == 1);
    CHECK(vec.front().color == Color::RED);
    CHECK(vec.front().fruit == BANANA);
    sqlite.delete_records_s<test_enum_with_name_t>();
    vec = sqlite.query_s<test_enum_with_name_t>();
    CHECK(vec.size() == 0);
  }
}

struct test_bool_t {
  bool ok;
  int id;
};
REGISTER_AUTO_KEY(test_bool_t, id)

TEST_CASE("test bool") {
#ifdef ORMPP_ENABLE_MYSQL
  dbng<mysql> mysql;
  if (mysql.connect(ip, username, password, db)) {
    mysql.execute("drop table if exists test_bool_t");
    mysql.create_datatable<test_bool_t>(ormpp_auto_key{"id"});
    mysql.insert(test_bool_t{true});
    auto vec = mysql.query_s<test_bool_t>();
    CHECK(vec.size() == 1);
    CHECK(vec.front().ok == true);
    mysql.delete_records_s<test_bool_t>();
    mysql.insert(test_bool_t{false});
    vec = mysql.query_s<test_bool_t>();
    CHECK(vec.size() == 1);
    CHECK(vec.front().ok == false);
  }
#endif
#ifdef ORMPP_ENABLE_PG
  dbng<postgresql> postgres;
  if (postgres.connect(ip, username, password, db)) {
    postgres.execute("drop table if exists test_bool_t");
    postgres.create_datatable<test_bool_t>(ormpp_auto_key{"id"});
    postgres.insert(test_bool_t{true});
    auto vec = postgres.query_s<test_bool_t>();
    CHECK(vec.size() == 1);
    CHECK(vec.front().ok == true);
    postgres.delete_records_s<test_bool_t>();
    postgres.insert(test_bool_t{false});
    vec = postgres.query_s<test_bool_t>();
    CHECK(vec.size() == 1);
    CHECK(vec.front().ok == false);
  }
#endif
  dbng<sqlite> sqlite;
#ifdef SQLITE_HAS_CODEC
  if (sqlite.connect(db, password)) {
#else
  if (sqlite.connect(db)) {
#endif
    sqlite.execute("drop table if exists test_bool_t");
    sqlite.create_datatable<test_bool_t>(ormpp_auto_key{"id"});
    sqlite.insert(test_bool_t{true});
    auto vec = sqlite.query_s<test_bool_t>();
    CHECK(vec.size() == 1);
    CHECK(vec.front().ok == true);
    sqlite.delete_records_s<test_bool_t>();
    sqlite.insert(test_bool_t{false});
    vec = sqlite.query_s<test_bool_t>();
    CHECK(vec.size() == 1);
    CHECK(vec.front().ok == false);
  }
}

struct alias {
  int id;
  std::string name;
  static constexpr auto get_alias_field_names(alias *) {
    return std::array{ylt::reflection::field_alias_t{"alias_id", 0},
                      ylt::reflection::field_alias_t{"alias_name", 1}};
  }
  static constexpr std::string_view get_alias_struct_name(alias *) {
    return "t_alias";
  }
};

TEST_CASE("alias") {
#ifdef ORMPP_ENABLE_MYSQL
  dbng<mysql> mysql;
  if (mysql.connect(ip, username, password, db)) {
    mysql.execute("drop table if exists t_alias;");
    mysql.create_datatable<alias>(ormpp_auto_key{"alias_id"});
    mysql.insert<alias>({0, "purecpp"});
    auto vec = mysql.query_s<alias>();
    CHECK(vec.front().name == "purecpp");
  }
#endif
#ifdef ORMPP_ENABLE_PG
  dbng<postgresql> postgres;
  if (postgres.connect(ip, username, password, db)) {
    postgres.execute("drop table if exists t_alias;");
    postgres.create_datatable<alias>(ormpp_auto_key{"alias_id"});
    postgres.insert<alias>({0, "purecpp"});
    auto vec = postgres.query_s<alias>();
    CHECK(vec.front().name == "purecpp");
  }
#endif
  dbng<sqlite> sqlite;
#ifdef SQLITE_HAS_CODEC
  if (sqlite.connect(db, password)) {
#else
  if (sqlite.connect(db)) {
#endif
    sqlite.execute("drop table if exists t_alias;");
    sqlite.create_datatable<alias>(ormpp_auto_key{"alias_id"});
    alias al{.name = "purecpp"};
    sqlite.insert(al);
    sqlite.insert(al);
    auto vec = sqlite.query_s<alias>();
    CHECK(vec.front().name == "purecpp");
  }
}

#ifdef ORMPP_ENABLE_PG
TEST_CASE("pg update") {
  dbng<postgresql> postgres;
  if (postgres.connect(ip, username, password, db)) {
    postgres.execute("drop table if exists person");
    postgres.create_datatable<person>(ormpp_auto_key{"id"});
    postgres.insert<person>({"purecpp"});
    auto vec1 = postgres.query_s<person>();
    CHECK(vec1.size() == 1);
    vec1.front().name = "other";
    postgres.update<person>(vec1.front());
    auto vec2 = postgres.query_s<person>();
    CHECK(vec2.size() == 1);
    CHECK(vec2.front().name == "other");
    CHECK(vec1.front().id == vec2.front().id);
  }
}
#endif

#if 0
TEST_CASE("update section filed") {
#ifdef ORMPP_ENABLE_MYSQL
  dbng<mysql> mysql;
  if (mysql.connect(ip, username, password, db)) {
    mysql.execute("drop table if exists person");
    mysql.create_datatable<person>(ormpp_auto_key{"id"});
    mysql.insert<person>({"person_a", 1});
    mysql.insert<person>({"person_b", 2});
    mysql.update_some<&person::name>(person{"purecpp_a", 0, 1});
    mysql.update_some<&person::name>(person{"purecpp_b"}, "id=2");
    auto vec1 = mysql.query_s<person>("id=?", 1);
    auto vec2 = mysql.query_s<person>("id=?", 2);
    CHECK(vec1.size() == 1);
    CHECK(vec2.size() == 1);
    CHECK(vec1.front().name == "purecpp_a");
    CHECK(vec2.front().name == "purecpp_b");
    mysql.update_some<&person::age, &person::name>(
        person{"purecpp_aa", 111, 1});
    mysql.update_some<&person::age, &person::name>(person{"purecpp_bb", 222},
                                                   "id=2");
    vec1 = mysql.query_s<person>("id=?", 1);
    vec2 = mysql.query_s<person>("id=?", 2);
    CHECK(vec1.size() == 1);
    CHECK(vec2.size() == 1);
    CHECK(vec1.front().age == 111);
    CHECK(vec2.front().age == 222);
    CHECK(vec1.front().name == "purecpp_aa");
    CHECK(vec2.front().name == "purecpp_bb");
    mysql.update_some<&person::name, &person::age>(
        person{"purecpp_aaa", 333, 1});
    mysql.update_some<&person::name, &person::age>(person{"purecpp_bbb", 444},
                                                   "id=2");
    vec1 = mysql.query_s<person>("id=?", 1);
    vec2 = mysql.query_s<person>("id=?", 2);
    CHECK(vec1.size() == 1);
    CHECK(vec2.size() == 1);
    CHECK(vec1.front().age == 333);
    CHECK(vec2.front().age == 444);
    CHECK(vec1.front().name == "purecpp_aaa");
    CHECK(vec2.front().name == "purecpp_bbb");
    mysql.update_some<&person::name, &person::age>(std::vector<person>{
        {"purecpp_aaaa", 555, 1}, {"purecpp_bbbb", 666, 2}});
    vec1 = mysql.query_s<person>("id=?", 1);
    vec2 = mysql.query_s<person>("id=?", 2);
    CHECK(vec1.size() == 1);
    CHECK(vec2.size() == 1);
    CHECK(vec1.front().age == 555);
    CHECK(vec2.front().age == 666);
    CHECK(vec1.front().name == "purecpp_aaaa");
    CHECK(vec2.front().name == "purecpp_bbbb");
  }
#endif
#ifdef ORMPP_ENABLE_PG
  dbng<postgresql> postgres;
  if (postgres.connect(ip, username, password, db)) {
    postgres.execute("drop table if exists person");
    postgres.create_datatable<person>(ormpp_auto_key{"id"});
    postgres.insert<person>({"person_a", 1});
    postgres.insert<person>({"person_b", 2});
    postgres.update_some<&person::name>(person{"purecpp_a", 0, 1});
    postgres.update_some<&person::name>(person{"purecpp_b"}, "id=2");
    auto vec1 = postgres.query_s<person>("id=$1", 1);
    auto vec2 = postgres.query_s<person>("id=$1", 2);
    CHECK(vec1.size() == 1);
    CHECK(vec2.size() == 1);
    CHECK(vec1.front().name == "purecpp_a");
    CHECK(vec2.front().name == "purecpp_b");
    postgres.update_some<&person::age, &person::name>(
        person{"purecpp_aa", 111, 1});
    postgres.update_some<&person::age, &person::name>(person{"purecpp_bb", 222},
                                                      "id=2");
    vec1 = postgres.query_s<person>("id=$1", 1);
    vec2 = postgres.query_s<person>("id=$1", 2);
    CHECK(vec1.size() == 1);
    CHECK(vec2.size() == 1);
    CHECK(vec1.front().age == 111);
    CHECK(vec2.front().age == 222);
    CHECK(vec1.front().name == "purecpp_aa");
    CHECK(vec2.front().name == "purecpp_bb");
    postgres.update_some<&person::name, &person::age>(
        person{"purecpp_aaa", 333, 1});
    postgres.update_some<&person::name, &person::age>(
        person{"purecpp_bbb", 444}, "id=2");
    vec1 = postgres.query_s<person>("id=$1", 1);
    vec2 = postgres.query_s<person>("id=$1", 2);
    CHECK(vec1.size() == 1);
    CHECK(vec2.size() == 1);
    CHECK(vec1.front().age == 333);
    CHECK(vec2.front().age == 444);
    CHECK(vec1.front().name == "purecpp_aaa");
    CHECK(vec2.front().name == "purecpp_bbb");
    postgres.update_some<&person::name, &person::age>(std::vector<person>{
        {"purecpp_aaaa", 555, 1}, {"purecpp_bbbb", 666, 2}});
    vec1 = postgres.query_s<person>("id=$1", 1);
    vec2 = postgres.query_s<person>("id=$1", 2);
    CHECK(vec1.size() == 1);
    CHECK(vec2.size() == 1);
    CHECK(vec1.front().age == 555);
    CHECK(vec2.front().age == 666);
    CHECK(vec1.front().name == "purecpp_aaaa");
    CHECK(vec2.front().name == "purecpp_bbbb");
  }
#endif
  dbng<sqlite> sqlite;
#ifdef SQLITE_HAS_CODEC
  if (sqlite.connect(db, password)) {
#else
  if (sqlite.connect(db)) {
#endif
    sqlite.execute("drop table if exists person");
    sqlite.create_datatable<person>(ormpp_auto_key{"id"});
    sqlite.insert<person>({"person_a", 1});
    sqlite.insert<person>({"person_b", 2});
    sqlite.update_some<&person::name>(person{"purecpp_a", 0, 1});
    sqlite.update_some<&person::name>(person{"purecpp_b"}, "id=2");
    auto vec1 = sqlite.query_s<person>("id=?", 1);
    auto vec2 = sqlite.query_s<person>("id=?", 2);
    CHECK(vec1.size() == 1);
    CHECK(vec2.size() == 1);
    CHECK(vec1.front().name == "purecpp_a");
    CHECK(vec2.front().name == "purecpp_b");
    sqlite.update_some<&person::age, &person::name>(
        person{"purecpp_aa", 111, 1});
    sqlite.update_some<&person::age, &person::name>(person{"purecpp_bb", 222},
                                                    "id=2");
    vec1 = sqlite.query_s<person>("id=?", 1);
    vec2 = sqlite.query_s<person>("id=?", 2);
    CHECK(vec1.size() == 1);
    CHECK(vec2.size() == 1);
    CHECK(vec1.front().age == 111);
    CHECK(vec2.front().age == 222);
    CHECK(vec1.front().name == "purecpp_aa");
    CHECK(vec2.front().name == "purecpp_bb");
    sqlite.update_some<&person::name, &person::age>(
        person{"purecpp_aaa", 333, 1});
    sqlite.update_some<&person::name, &person::age>(person{"purecpp_bbb", 444},
                                                    "id=2");
    vec1 = sqlite.query_s<person>("id=?", 1);
    vec2 = sqlite.query_s<person>("id=?", 2);
    CHECK(vec1.size() == 1);
    CHECK(vec2.size() == 1);
    CHECK(vec1.front().age == 333);
    CHECK(vec2.front().age == 444);
    CHECK(vec1.front().name == "purecpp_aaa");
    CHECK(vec2.front().name == "purecpp_bbb");
    sqlite.update_some<&person::name, &person::age>(std::vector<person>{
        {"purecpp_aaaa", 555, 1}, {"purecpp_bbbb", 666, 2}});
    vec1 = sqlite.query_s<person>("id=?", 1);
    vec2 = sqlite.query_s<person>("id=?", 2);
    CHECK(vec1.size() == 1);
    CHECK(vec2.size() == 1);
    CHECK(vec1.front().age == 555);
    CHECK(vec2.front().age == 666);
    CHECK(vec1.front().name == "purecpp_aaaa");
    CHECK(vec2.front().name == "purecpp_bbbb");
  }
}
#endif

struct unsigned_type_t {
  uint8_t a;
  uint16_t b;
  uint32_t c;
  uint64_t d;
  int8_t e;
  int16_t f;
  int32_t g;
  int64_t h;
  std::string_view v;
  int id;
};
REGISTER_AUTO_KEY(unsigned_type_t, id)

TEST_CASE("unsigned type") {
#ifdef ORMPP_ENABLE_MYSQL
  dbng<mysql> mysql;
  if (mysql.connect(ip, username, password, db)) {
    mysql.execute("drop table if exists unsigned_type_t");
    mysql.create_datatable<unsigned_type_t>();
    auto id = mysql.get_insert_id_after_insert(
        unsigned_type_t{1, 2, 3, 4, 5, 6, 7, 8, "purecpp"});
    CHECK(id > 0);
    auto vec = mysql.query_s<unsigned_type_t>();
    CHECK(vec.size() == 1);
    CHECK(vec.front().a == 1);
    CHECK(vec.front().b == 2);
    CHECK(vec.front().c == 3);
    CHECK(vec.front().d == 4);
    CHECK(vec.front().e == 5);
    CHECK(vec.front().f == 6);
    CHECK(vec.front().g == 7);
    CHECK(vec.front().h == 8);
    CHECK(vec.front().v == "purecpp");

#if defined(WIN32) && defined(_MSC_VER)
#undef max
#undef min
#endif

    // check max
    unsigned_type_t max_item{std::numeric_limits<uint8_t>::max(),
                             std::numeric_limits<uint16_t>::max(),
                             std::numeric_limits<uint32_t>::max(),
                             std::numeric_limits<uint64_t>::max(),
                             std::numeric_limits<int8_t>::max(),
                             std::numeric_limits<int16_t>::max(),
                             std::numeric_limits<int32_t>::max(),
                             std::numeric_limits<int64_t>::max(),
                             "purecpp_max"};
    std::string max_item_json;
    iguana::to_json(max_item, max_item_json);
    std::cout << max_item_json << std::endl;
    id = mysql.get_insert_id_after_insert(max_item);
    CHECK(id > 0);
    vec = mysql.select(ormpp::all)
              .from<unsigned_type_t>()
              .where(col(&unsigned_type_t::id).param())
              .collect(id);
    CHECK(vec.size() == 1);
    auto item = vec.front();
    CHECK(item.a == std::numeric_limits<uint8_t>::max());
    CHECK(item.b == std::numeric_limits<uint16_t>::max());
    CHECK(item.c == std::numeric_limits<uint32_t>::max());
    CHECK(item.d == std::numeric_limits<uint64_t>::max());
    CHECK(item.e == std::numeric_limits<int8_t>::max());
    CHECK(item.f == std::numeric_limits<int16_t>::max());
    CHECK(item.g == std::numeric_limits<int32_t>::max());
    CHECK(item.h == std::numeric_limits<int64_t>::max());
    CHECK(item.v == "purecpp_max");

    // check min
    unsigned_type_t min_item{std::numeric_limits<uint8_t>::min(),
                             std::numeric_limits<uint16_t>::min(),
                             std::numeric_limits<uint32_t>::min(),
                             std::numeric_limits<uint64_t>::min(),
                             std::numeric_limits<int8_t>::min(),
                             std::numeric_limits<int16_t>::min(),
                             std::numeric_limits<int32_t>::min(),
                             std::numeric_limits<int64_t>::min(),
                             "purecpp_min"};
    std::string min_item_json;
    iguana::to_json(min_item, min_item_json);
    std::cout << min_item_json << std::endl;
    id = mysql.get_insert_id_after_insert(min_item);
    CHECK(id > 0);
    vec = mysql.select(ormpp::all)
              .from<unsigned_type_t>()
              .where(col(&unsigned_type_t::id).param())
              .collect(id);
    CHECK(vec.size() == 1);
    item = vec.front();
    CHECK(item.a == std::numeric_limits<uint8_t>::min());
    CHECK(item.b == std::numeric_limits<uint16_t>::min());
    CHECK(item.c == std::numeric_limits<uint32_t>::min());
    CHECK(item.d == std::numeric_limits<uint64_t>::min());
    CHECK(item.e == std::numeric_limits<int8_t>::min());
    CHECK(item.f == std::numeric_limits<int16_t>::min());
    CHECK(item.g == std::numeric_limits<int32_t>::min());
    CHECK(item.h == std::numeric_limits<int64_t>::min());
    CHECK(item.v == "purecpp_min");
  }
#endif
#ifdef ORMPP_ENABLE_PG
  dbng<postgresql> postgres;
  if (postgres.connect(ip, username, password, db)) {
    postgres.execute("drop table if exists unsigned_type_t");
    postgres.create_datatable<unsigned_type_t>();
    auto id = postgres.get_insert_id_after_insert(
        unsigned_type_t{1, 2, 3, 4, 5, 6, 7, 8, "purecpp"});
    auto vec = postgres.query_s<unsigned_type_t>();
    CHECK(vec.size() == 1);
    CHECK(vec.front().a == 1);
    CHECK(vec.front().b == 2);
    CHECK(vec.front().c == 3);
    CHECK(vec.front().d == 4);
    CHECK(vec.front().e == 5);
    CHECK(vec.front().f == 6);
    CHECK(vec.front().g == 7);
    CHECK(vec.front().h == 8);
    CHECK(vec.front().v == "purecpp");
  }
#endif
  dbng<sqlite> sqlite;
#ifdef SQLITE_HAS_CODEC
  if (sqlite.connect(db, password)) {
#else
  if (sqlite.connect(db)) {
#endif
    sqlite.execute("drop table if exists unsigned_type_t");
    sqlite.create_datatable<unsigned_type_t>();
    auto id = sqlite.get_insert_id_after_insert(
        unsigned_type_t{1, 2, 3, 4, 5, 6, 7, 8, "purecpp"});
    auto vec = sqlite.query_s<unsigned_type_t>();
    CHECK(id == 1);
    CHECK(vec.size() == 1);
    CHECK(vec.front().a == 1);
    CHECK(vec.front().b == 2);
    CHECK(vec.front().c == 3);
    CHECK(vec.front().d == 4);
    CHECK(vec.front().e == 5);
    CHECK(vec.front().f == 6);
    CHECK(vec.front().g == 7);
    CHECK(vec.front().h == 8);
    CHECK(vec.front().v == "purecpp");
  }
}

TEST_CASE("builder range partition interfaces") {
  auto p202405 = range_partition("p202405", 202405, 202406);
  auto p202406 = range_partition("p202406", 202406, 202407);
  auto p202407 = range_partition("p202407", 202407, 202408);

#ifdef ORMPP_ENABLE_MYSQL
  dbng<mysql> mysql;
  if (mysql.connect(ip, username, password, db)) {
    mysql.execute("drop table if exists ormpp_partition_log");
    CHECK(mysql.create_table<ormpp_partition_log>()
              .primary_key(col(&ormpp_partition_log::id),
                           col(&ormpp_partition_log::bucket))
              .partition_by_range(col(&ormpp_partition_log::bucket))
              .partition(p202405)
              .partition(p202406)
              .execute());

    CHECK(mysql.insert(ormpp_partition_log{1, 202405, "old"}) == 1);
    CHECK(mysql.insert(ormpp_partition_log{2, 202406, "current"}) == 1);
    CHECK(mysql.remove<ormpp_partition_log>()
              .partition(col(&ormpp_partition_log::bucket), p202405)
              .execute_all() == 1);
    CHECK(mysql.query_s<ormpp_partition_log>("bucket=?", 202405).empty());

    CHECK(mysql.alter_table<ormpp_partition_log>()
              .clear_partition(col(&ormpp_partition_log::bucket), p202406)
              .execute());
    CHECK(mysql.query_s<ormpp_partition_log>().empty());

    CHECK(mysql.alter_table<ormpp_partition_log>()
              .add_partition(col(&ormpp_partition_log::bucket), p202407)
              .drop_partition(p202407)
              .execute());
  }
#endif

#ifdef ORMPP_ENABLE_PG
  dbng<postgresql> postgres;
  if (postgres.connect(ip, username, password, db)) {
    postgres.execute("drop table if exists ormpp_partition_log cascade");
    CHECK(postgres.create_table<ormpp_partition_log>()
              .primary_key(col(&ormpp_partition_log::id),
                           col(&ormpp_partition_log::bucket))
              .partition_by_range(col(&ormpp_partition_log::bucket))
              .partition(p202405)
              .partition(p202406)
              .execute());

    CHECK(postgres.insert(ormpp_partition_log{1, 202405, "old"}) == 1);
    CHECK(postgres.insert(ormpp_partition_log{2, 202406, "current"}) == 1);
    CHECK(postgres.remove<ormpp_partition_log>()
              .partition(col(&ormpp_partition_log::bucket), p202405)
              .execute_all() == 1);
    CHECK(postgres.query_s<ormpp_partition_log>("bucket=$1", 202405).empty());

    CHECK(postgres.alter_table<ormpp_partition_log>()
              .clear_partition(col(&ormpp_partition_log::bucket), p202406)
              .execute());
    CHECK(postgres.query_s<ormpp_partition_log>().empty());

    CHECK(postgres.alter_table<ormpp_partition_log>()
              .add_partition(col(&ormpp_partition_log::bucket), p202407)
              .drop_partition(p202407)
              .execute());
  }
#endif

  dbng<sqlite> sqlite;
#ifdef SQLITE_HAS_CODEC
  if (sqlite.connect(db, password)) {
#else
  if (sqlite.connect(db)) {
#endif
    sqlite.execute("drop table if exists ormpp_partition_log");
    CHECK(sqlite.create_table<ormpp_partition_log>()
              .primary_key(col(&ormpp_partition_log::id),
                           col(&ormpp_partition_log::bucket))
              .partition_by_range(col(&ormpp_partition_log::bucket))
              .partition(p202405)
              .partition(p202406)
              .execute());

    CHECK(sqlite.insert(ormpp_partition_log{1, 202405, "old"}) == 1);
    CHECK(sqlite.insert(ormpp_partition_log{2, 202406, "current"}) == 1);
    CHECK(sqlite.remove<ormpp_partition_log>()
              .partition(col(&ormpp_partition_log::bucket), p202405)
              .execute_all() == 1);
    CHECK(sqlite.query_s<ormpp_partition_log>("bucket=?", 202405).empty());

    CHECK(sqlite.alter_table<ormpp_partition_log>()
              .clear_partition(col(&ormpp_partition_log::bucket), p202406)
              .execute());
    CHECK(sqlite.query_s<ormpp_partition_log>().empty());

    CHECK(sqlite.alter_table<ormpp_partition_log>()
              .add_partition(col(&ormpp_partition_log::bucket), p202407)
              .execute());
    CHECK_FALSE(sqlite.alter_table<ormpp_partition_log>()
                    .drop_partition(p202407)
                    .execute());
    CHECK_FALSE(sqlite.create_table<ormpp_partition_log>()
                    .partition_by_range(col(&ormpp_partition_log::bucket))
                    .partition(range_partition("bad-name", 1, 2))
                    .execute());
  }
}

TEST_CASE("postgresql alter table add_index uses if not exists") {
  alter_table_builder<builder_person, fake_postgresql_db *> builder{nullptr};
  builder.add_index("idx_builder_person_name", col(&builder_person::name));

  REQUIRE(builder.ops_.size() == 1);

  std::string sql;
  CHECK(
      builder.build_operation_sql(builder.ops_.front(), "builder_person", sql));
  CHECK(sql ==
        "CREATE INDEX IF NOT EXISTS idx_builder_person_name ON "
        "builder_person(name)");
}

#if __cplusplus >= 202002L

struct region_model {
  int id;
  double d_score;
  float f_score;
  std::string name;
  static constexpr std::string_view get_alias_struct_name(region_model *) {
    return "region";
  }
  int get_id() const { return id; }

  std::string to_json() {
    iguana::string_stream json;
    iguana::to_json(*this, json);
    return std::move(json);
  }
};
// REGISTER_AUTO_KEY(region_model, id)
REGISTER_CONFLICT_KEY(region_model, id)

TEST_CASE("builder interfaces") {
#ifdef ORMPP_ENABLE_MYSQL
  dbng<mysql> mysql;
  if (mysql.connect(ip, username, password, db)) {
    mysql.execute("drop table if exists builder_person");
    CHECK(mysql.create_table<builder_person>()
              .auto_increment(col(&builder_person::id))
              .not_null(col(&builder_person::name), col(&builder_person::age))
              .execute());

    CHECK(mysql.insert(builder_person{"tom", 18, 0, 0}) == 1);
    CHECK(mysql.update<builder_person>()
              .set(col(&builder_person::name), "jerry")
              .set(col(&builder_person::age), 20)
              .where(col(&builder_person::id) == 1)
              .execute() == 1);
    auto vec = mysql.query_s<builder_person>("id=1");
    CHECK(vec.size() == 1);
    CHECK(vec.front().name == "jerry");
    CHECK(vec.front().age == 20);

    CHECK(mysql.update<builder_person>()
              .set(col(&builder_person::score), 99)
              .where(col(&builder_person::id) == 1)
              .execute() == 1);

    CHECK(mysql.alter_table<builder_person>()
              .add_index("idx_builder_person_age", col(&builder_person::age))
              .drop_index("idx_builder_person_age")
              .execute());

    CHECK(mysql.remove<builder_person>()
              .where(col(&builder_person::id) == 1)
              .execute() == 1);
    CHECK(mysql.query_s<builder_person>().empty());
  }
#endif

#ifdef ORMPP_ENABLE_PG
  dbng<postgresql> postgres;
  if (postgres.connect(ip, username, password, db)) {
    postgres.execute("drop table if exists builder_person");
    CHECK(postgres.create_table<builder_person>()
              .auto_increment(col(&builder_person::id))
              .not_null(col(&builder_person::name), col(&builder_person::age))
              .execute());

    CHECK(postgres.insert(builder_person{"tom", 18, 0, 0}) == 1);
    CHECK(postgres.update<builder_person>()
              .set(col(&builder_person::name), "jerry")
              .set(col(&builder_person::age), 20)
              .where(col(&builder_person::id) == 1)
              .execute() == 1);
    auto vec = postgres.query_s<builder_person>("id=1");
    CHECK(vec.size() == 1);
    CHECK(vec.front().name == "jerry");
    CHECK(vec.front().age == 20);

    CHECK(postgres.update<builder_person>()
              .set(col(&builder_person::score), 0)
              .where(col(&builder_person::id) == 1)
              .execute() == 1);

    CHECK(postgres.alter_table<builder_person>()
              .add_index("idx_builder_person_name", col(&builder_person::name))
              .drop_index("idx_builder_person_name")
              .execute());

    CHECK(postgres.remove<builder_person>()
              .where(col(&builder_person::id) == 1)
              .execute() == 1);
    CHECK(postgres.query_s<builder_person>().empty());
  }
#endif

  dbng<sqlite> sqlite;
#ifdef SQLITE_HAS_CODEC
  if (sqlite.connect(db, password)) {
#else
  if (sqlite.connect(db)) {
#endif
    sqlite.execute("drop table if exists builder_person");
    CHECK(sqlite.create_table<builder_person>()
              .auto_increment(col(&builder_person::id))
              .not_null(col(&builder_person::name), col(&builder_person::age))
              .default_value(col(&builder_person::score), 0)
              .execute());

    CHECK(sqlite.insert(builder_person{"tom", 18, 0, 0}) == 1);
    CHECK(sqlite.update<builder_person>()
              .set(col(&builder_person::name), "jerry")
              .set(col(&builder_person::age), 20)
              .where(col(&builder_person::id) == 1)
              .execute() == 1);
    auto vec = sqlite.query_s<builder_person>("id=1");
    CHECK(vec.size() == 1);
    CHECK(vec.front().name == "jerry");
    CHECK(vec.front().age == 20);

    CHECK(sqlite.update<builder_person>()
              .set(col(&builder_person::score), 0)
              .where(col(&builder_person::id) == 1)
              .execute() == 1);

    CHECK(sqlite.alter_table<builder_person>()
              .add_index("idx_builder_person_name", col(&builder_person::name))
              .drop_index("idx_builder_person_name")
              .execute());

    CHECK(sqlite.remove<builder_person>()
              .where(col(&builder_person::id) == 1)
              .execute() == 1);
    CHECK(sqlite.query_s<builder_person>().empty());
  }
}

TEST_CASE("struct with function") {
  std::string region_type = "region_type";
  region_model region;
  region.id = 1;
  region.d_score = 1.1;
  region.f_score = 1.2f;
  region.name = "region_name";
  CHECK(region.name == "region_name");
  std::cout << region.to_json() << std::endl;

#ifdef ORMPP_ENABLE_MYSQL
  dbng<mysql> mysql;
  if (mysql.connect(ip, username, password, db)) {
    mysql.execute("drop table if exists region");
    mysql.create_datatable<region_model>();
    mysql.insert(region);

    auto vec = mysql.query_s<region_model>();
    CHECK(vec.size() == 1);
    region.name = "purecpp";
    mysql.update_some<&region_model::name>(region);
    vec.clear();
    CHECK(vec.empty());
    vec = mysql.query_s<region_model>();
    CHECK(vec.size() == 1);
    CHECK(vec.front().name == "purecpp");
    CHECK(mysql.delete_records_s<region_model>("name=?", "purecpp") == 1);
  }
#endif

#ifdef ORMPP_ENABLE_PG
  dbng<postgresql> postgres;
  if (postgres.connect(ip, username, password, db)) {
    postgres.execute("drop table if exists region");
    postgres.create_datatable<region_model>();
    postgres.insert(region);
    auto vec = postgres.query_s<region_model>();
    CHECK(vec.size() == 1);

    region.name = "purecpp";
    postgres.update_some<&region_model::name>(region);
    vec.clear();
    CHECK(vec.empty());
    vec = postgres.query_s<region_model>();
    CHECK(vec.size() == 1);
    CHECK(vec.front().name == "purecpp");
    CHECK(postgres.delete_records_s<region_model>("name=$1", "purecpp") == 1);
  }
#endif

  dbng<sqlite> sqlite;
#ifdef SQLITE_HAS_CODEC
  if (sqlite.connect(db, password)) {
#else
  if (sqlite.connect(db)) {
#endif
    auto result = sqlite.execute("drop table if exists region");
    CHECK(result);
    result = sqlite.create_datatable<region_model>();
    CHECK(result);
    CHECK(sqlite.insert(region));
    auto vec = sqlite.query_s<region_model>();
    CHECK(vec.size() == 1);

    region.name = "purecpp";
    sqlite.update_some<&region_model::name>(region);
    vec.clear();
    CHECK(vec.empty());
    vec = sqlite.query_s<region_model>();
    CHECK(vec.size() == 1);
    CHECK(vec.front().name == "purecpp");
    CHECK(sqlite.delete_records_s<region_model>("name=?", "purecpp") == 1);
  }
}
#endif

namespace ns_test {
struct person_with_namespace {
  int id;
  std::string name;
  int age;
};
REGISTER_AUTO_KEY(person_with_namespace, id)

struct student_with_namespace {
  int code;
  std::string name;
  char sex;
  int age;
  double dm;
  std::string classroom;
};
REGISTER_CONFLICT_KEY(student_with_namespace, code)

struct department {
  int id;
  std::string name;
  int manager_id;
};
REGISTER_AUTO_KEY(department, id)

namespace nested_ns {
namespace inner {
struct user_info {
  int id;
  std::string username;
  std::string email;
  int status;
};
REGISTER_AUTO_KEY(user_info, id)
}  // namespace inner
}  // namespace nested_ns
}  // namespace ns_test

TEST_CASE("test get_conflict_keys function") {
  {
    auto db_type = DBType::mysql;
    auto key1s = ormpp::get_conflict_keys<student>(db_type);
    CHECK(key1s.size() == 1);
    CHECK(key1s[0] == "`code`");

    auto key2s = ormpp::get_conflict_keys<test_ns::message_clear>(db_type);
    CHECK(key2s.size() == 2);
    CHECK(key2s[0] == "`room_id`");
    CHECK(key2s[1] == "`user_id`");

    auto key3s =
        ormpp::get_conflict_keys<ns_test::student_with_namespace>(db_type);
    CHECK(key3s.size() == 1);
    CHECK(key3s[0] == "`code`");

    auto key4s = ormpp::get_conflict_keys<person>(db_type);
    CHECK(key4s.size() == 1);
    CHECK(key4s[0] == "`id`");

    auto key5s =
        ormpp::get_conflict_keys<ns_test::person_with_namespace>(db_type);
    CHECK(key5s.size() == 1);
    CHECK(key5s[0] == "`id`");

    auto key6s = ormpp::get_conflict_keys<simple>(db_type);
    CHECK(key6s.empty());
  }

  std::vector db_types = {DBType::postgresql, DBType::sqlite};
  for (const auto db_type : db_types) {
    auto key1s = ormpp::get_conflict_keys<student>(db_type);
    CHECK(key1s.size() == 1);
    CHECK(key1s[0] == "code");

    auto key2s = ormpp::get_conflict_keys<test_ns::message_clear>(db_type);
    CHECK(key2s.size() == 2);
    CHECK(key2s[0] == "room_id");
    CHECK(key2s[1] == "user_id");

    auto key3s =
        ormpp::get_conflict_keys<ns_test::student_with_namespace>(db_type);
    CHECK(key3s.size() == 1);
    CHECK(key3s[0] == "code");

    auto key4s = ormpp::get_conflict_keys<person>(db_type);
    CHECK(key4s.size() == 1);
    CHECK(key4s[0] == "id");

    auto key5s =
        ormpp::get_conflict_keys<ns_test::person_with_namespace>(db_type);
    CHECK(key5s.size() == 1);
    CHECK(key5s[0] == "id");

    auto key6s = ormpp::get_conflict_keys<simple>(db_type);
    CHECK(key6s.empty());
  }
}

TEST_CASE(
    "generate update sql trims trailing spaces without dropping predicates") {
  CHECK(ormpp::generate_update_sql<wuliao_index_info>(DBType::mysql) ==
        "update yj_wuliaoindex set `id`=?,`number`=? where 1=1 and `id`=?");
  CHECK(ormpp::generate_update_sql<no_key_update_info>(DBType::mysql).empty());
  CHECK(ormpp::generate_update_sql<no_key_update_info>(DBType::mysql, "id=1") ==
        "update no_key_update_info set `id`=?,`code`=?,`age`=? where 1=1 and "
        "id=1");
}

TEST_CASE("create table with namespace") {
#ifdef ORMPP_ENABLE_MYSQL
  dbng<mysql> mysql;
  if (mysql.connect(ip, username, password, db)) {
    mysql.execute("drop table if exists person_with_namespace");
    REQUIRE(mysql.create_datatable<ns_test::person_with_namespace>(
        ormpp_auto_key{"id"}));
    REQUIRE(mysql.insert(ns_test::person_with_namespace{0, "tom", 18}) == 1);
    auto vec = mysql.query_s<ns_test::person_with_namespace>();
    CHECK(vec.size() == 1);
    CHECK(vec.front().name == "tom");
    CHECK(vec.front().age == 18);
  }
#endif

#ifdef ORMPP_ENABLE_PG
  dbng<postgresql> postgres;
  if (postgres.connect(ip, username, password, db)) {
    postgres.execute("drop table if exists person_with_namespace");
    REQUIRE(postgres.create_datatable<ns_test::person_with_namespace>(
        ormpp_auto_key{"id"}));
    REQUIRE(postgres.insert(ns_test::person_with_namespace{0, "tom", 18}) == 1);
    auto vec = postgres.query_s<ns_test::person_with_namespace>();
    CHECK(vec.size() == 1);
    CHECK(vec.front().name == "tom");
    CHECK(vec.front().age == 18);
  }
#endif

  dbng<sqlite> sqlite;
#ifdef SQLITE_HAS_CODEC
  if (sqlite.connect(db, password)) {
#else
  if (sqlite.connect(db)) {
#endif
    sqlite.execute("drop table if exists person_with_namespace");
    REQUIRE(sqlite.create_datatable<ns_test::person_with_namespace>(
        ormpp_auto_key{"id"}));
    REQUIRE(sqlite.insert(ns_test::person_with_namespace{0, "tom", 18}) == 1);
    auto vec = sqlite.query_s<ns_test::person_with_namespace>();
    CHECK(vec.size() == 1);
    CHECK(vec.front().name == "tom");
    CHECK(vec.front().age == 18);
  }
}

TEST_CASE("insert with namespace") {
  ns_test::student_with_namespace s = {1, "tom", 0, 19, 1.5, "room2"};
  ns_test::student_with_namespace s1 = {2, "jack", 1, 20, 2.5, "room3"};
  ns_test::student_with_namespace s2 = {3, "mike", 2, 21, 3.5, "room4"};
  std::vector<ns_test::student_with_namespace> v{s1, s2};

#ifdef ORMPP_ENABLE_MYSQL
  dbng<mysql> mysql;
  if (mysql.connect(ip, username, password, db)) {
    mysql.execute("drop table if exists student_with_namespace");
    REQUIRE(mysql.create_datatable<ns_test::student_with_namespace>(
        ormpp_key{col_name(&ns_test::student_with_namespace::code)}));
    REQUIRE(mysql.insert(s) == 1);
    auto vec1 = mysql.query_s<ns_test::student_with_namespace>();
    CHECK(vec1.size() == 1);
    REQUIRE(mysql.insert(v) == 2);
    auto vec2 = mysql.query_s<ns_test::student_with_namespace>();
    CHECK(vec2.size() == 3);
  }
#endif

#ifdef ORMPP_ENABLE_PG
  dbng<postgresql> postgres;
  if (postgres.connect(ip, username, password, db)) {
    postgres.execute("drop table if exists student_with_namespace");
    REQUIRE(postgres.create_datatable<ns_test::student_with_namespace>(
        ormpp_key{col_name(&ns_test::student_with_namespace::code)}));
    REQUIRE(postgres.insert(s) == 1);
    auto vec1 = postgres.query_s<ns_test::student_with_namespace>();
    CHECK(vec1.size() == 1);
    REQUIRE(postgres.insert(v) == 2);
    auto vec2 = postgres.query_s<ns_test::student_with_namespace>();
    CHECK(vec2.size() == 3);
  }
#endif

  dbng<sqlite> sqlite;
#ifdef SQLITE_HAS_CODEC
  if (sqlite.connect(db, password)) {
#else
  if (sqlite.connect(db)) {
#endif
    sqlite.execute("drop table if exists student_with_namespace");
    REQUIRE(sqlite.create_datatable<ns_test::student_with_namespace>(
        ormpp_key{col_name(&ns_test::student_with_namespace::code)}));
    REQUIRE(sqlite.insert(s) == 1);
    auto vec1 = sqlite.query_s<ns_test::student_with_namespace>();
    CHECK(vec1.size() == 1);
    REQUIRE(sqlite.insert(v) == 2);
    auto vec2 = sqlite.query_s<ns_test::student_with_namespace>();
    CHECK(vec2.size() == 3);
  }
}

TEST_CASE("update with namespace") {
  ns_test::student_with_namespace s = {1, "tom", 0, 19, 1.5, "room2"};

#ifdef ORMPP_ENABLE_MYSQL
  dbng<mysql> mysql;
  if (mysql.connect(ip, username, password, db)) {
    mysql.execute("drop table if exists student_with_namespace");
    REQUIRE(mysql.create_datatable<ns_test::student_with_namespace>(
        ormpp_key{col_name(&ns_test::student_with_namespace::code)}));
    REQUIRE(mysql.insert(s) == 1);
    auto vec = mysql.query_s<ns_test::student_with_namespace>();
    CHECK(vec.size() == 1);
    vec.front().name = "test1";
    REQUIRE(mysql.update(vec.front()) == 1);
    auto vec2 = mysql.query_s<ns_test::student_with_namespace>();
    CHECK(vec2.front().name == "test1");
  }
#endif

#ifdef ORMPP_ENABLE_PG
  dbng<postgresql> postgres;
  if (postgres.connect(ip, username, password, db)) {
    postgres.execute("drop table if exists student_with_namespace");
    REQUIRE(postgres.create_datatable<ns_test::student_with_namespace>(
        ormpp_key{col_name(&ns_test::student_with_namespace::code)}));
    REQUIRE(postgres.insert(s) == 1);
    auto vec = postgres.query_s<ns_test::student_with_namespace>();
    CHECK(vec.size() == 1);
    vec.front().name = "test1";
    REQUIRE(postgres.update(vec.front()) == 1);
    auto vec2 = postgres.query_s<ns_test::student_with_namespace>();
    CHECK(vec2.front().name == "test1");
  }
#endif

  dbng<sqlite> sqlite;
#ifdef SQLITE_HAS_CODEC
  if (sqlite.connect(db, password)) {
#else
  if (sqlite.connect(db)) {
#endif
    sqlite.execute("drop table if exists student_with_namespace");
    REQUIRE(sqlite.create_datatable<ns_test::student_with_namespace>(
        ormpp_key{col_name(&ns_test::student_with_namespace::code)}));
    REQUIRE(sqlite.insert(s) == 1);
    auto vec = sqlite.query_s<ns_test::student_with_namespace>();
    CHECK(vec.size() == 1);
    vec.front().name = "test1";
    REQUIRE(sqlite.update(vec.front()) == 1);
    auto vec2 = sqlite.query_s<ns_test::student_with_namespace>();
    CHECK(vec2.front().name == "test1");
  }
}

TEST_CASE("delete with namespace") {
  ns_test::student_with_namespace s = {1, "tom", 0, 19, 1.5, "room2"};
  ns_test::student_with_namespace s1 = {2, "jack", 1, 20, 2.5, "room3"};
  ns_test::student_with_namespace s2 = {3, "mike", 2, 21, 3.5, "room4"};
  std::vector<ns_test::student_with_namespace> v{s, s1, s2};

#ifdef ORMPP_ENABLE_MYSQL
  dbng<mysql> mysql;
  if (mysql.connect(ip, username, password, db)) {
    mysql.execute("drop table if exists student_with_namespace");
    REQUIRE(mysql.create_datatable<ns_test::student_with_namespace>(
        ormpp_key{col_name(&ns_test::student_with_namespace::code)}));
    REQUIRE(mysql.insert(v) == 3);
    REQUIRE(mysql.delete_records_s<ns_test::student_with_namespace>("code=1") ==
            1);
    auto vec1 = mysql.query_s<ns_test::student_with_namespace>();
    CHECK(vec1.size() == 2);
    REQUIRE(mysql.delete_records_s<ns_test::student_with_namespace>() == 2);
    auto vec2 = mysql.query_s<ns_test::student_with_namespace>();
    CHECK(vec2.size() == 0);
  }
#endif

#ifdef ORMPP_ENABLE_PG
  dbng<postgresql> postgres;
  if (postgres.connect(ip, username, password, db)) {
    postgres.execute("drop table if exists student_with_namespace");
    REQUIRE(postgres.create_datatable<ns_test::student_with_namespace>(
        ormpp_key{col_name(&ns_test::student_with_namespace::code)}));
    REQUIRE(postgres.insert(v) == 3);
    REQUIRE(postgres.delete_records_s<ns_test::student_with_namespace>(
                "code=$1", 1) == 1);
    auto vec1 = postgres.query_s<ns_test::student_with_namespace>();
    CHECK(vec1.size() == 2);
    REQUIRE(postgres.delete_records_s<ns_test::student_with_namespace>() == 2);
    auto vec2 = postgres.query_s<ns_test::student_with_namespace>();
    CHECK(vec2.size() == 0);
  }
#endif

  dbng<sqlite> sqlite;
#ifdef SQLITE_HAS_CODEC
  if (sqlite.connect(db, password)) {
#else
  if (sqlite.connect(db)) {
#endif
    sqlite.execute("drop table if exists student_with_namespace");
    REQUIRE(sqlite.create_datatable<ns_test::student_with_namespace>(
        ormpp_key{col_name(&ns_test::student_with_namespace::code)}));
    REQUIRE(sqlite.insert(v) == 3);
    REQUIRE(sqlite.delete_records_s<ns_test::student_with_namespace>(
                "code=1") == 1);
    auto vec1 = sqlite.query_s<ns_test::student_with_namespace>();
    CHECK(vec1.size() == 2);
    REQUIRE(sqlite.delete_records_s<ns_test::student_with_namespace>() == 2);
    auto vec2 = sqlite.query_s<ns_test::student_with_namespace>();
    CHECK(vec2.size() == 0);
  }
}

TEST_CASE("chain query with namespace") {
#ifdef ORMPP_ENABLE_MYSQL
  dbng<mysql> mysql;
  if (mysql.connect(ip, username, password, db)) {
    mysql.execute("drop table if exists person_with_namespace");
    REQUIRE(mysql.create_datatable<ns_test::person_with_namespace>(
        ormpp_auto_key{"id"}));
    REQUIRE(mysql.insert(ns_test::person_with_namespace{0, "tom", 18}) == 1);
    REQUIRE(mysql.insert(ns_test::person_with_namespace{0, "jerry", 20}) == 1);
    REQUIRE(mysql.insert(ns_test::person_with_namespace{0, "mike", 22}) == 1);

    auto l = mysql.select(all)
                 .from<ns_test::person_with_namespace>()
                 .where(col(&ns_test::person_with_namespace::id).param())
                 .collect(2);
    CHECK(l.size() == 1);
    CHECK(l.front().name == "jerry");

    auto l1 = mysql.select(all)
                  .from<ns_test::person_with_namespace>()
                  .where(col(&ns_test::person_with_namespace::age) > 18)
                  .collect();
    CHECK(l1.size() == 2);

    auto l2 =
        mysql.select(all).from<ns_test::person_with_namespace>().collect();
    CHECK(l2.size() == 3);

    mysql.execute("drop table if exists department");
    REQUIRE(mysql.create_datatable<ns_test::department>(ormpp_auto_key{"id"}));
    REQUIRE(mysql.insert(ns_test::department{0, "Engineering", 1}) == 1);
    REQUIRE(mysql.insert(ns_test::department{0, "Sales", 2}) == 1);
    REQUIRE(mysql.insert(ns_test::department{0, "HR", 3}) == 1);

    auto l3 = mysql
                  .select(col(&ns_test::person_with_namespace::name),
                          col(&ns_test::department::name))
                  .from<ns_test::person_with_namespace>()
                  .inner_join(col(&ns_test::person_with_namespace::id),
                              col(&ns_test::department::manager_id))
                  .collect();
    CHECK(l3.size() >= 0);

    mysql.execute("drop table if exists department");
  }
#endif

#ifdef ORMPP_ENABLE_PG
  dbng<postgresql> postgres;
  if (postgres.connect(ip, username, password, db)) {
    postgres.execute("drop table if exists person_with_namespace");
    REQUIRE(postgres.create_datatable<ns_test::person_with_namespace>(
        ormpp_auto_key{"id"}));
    REQUIRE(postgres.insert(ns_test::person_with_namespace{0, "tom", 18}) == 1);
    REQUIRE(postgres.insert(ns_test::person_with_namespace{0, "jerry", 20}) ==
            1);
    REQUIRE(postgres.insert(ns_test::person_with_namespace{0, "mike", 22}) ==
            1);

    auto l = postgres.select(all)
                 .from<ns_test::person_with_namespace>()
                 .where(col(&ns_test::person_with_namespace::id).param())
                 .collect(2);
    CHECK(l.size() == 1);
    CHECK(l.front().name == "jerry");
  }
#endif

  dbng<sqlite> sqlite;
#ifdef SQLITE_HAS_CODEC
  if (sqlite.connect(db, password)) {
#else
  if (sqlite.connect(db)) {
#endif
    sqlite.execute("drop table if exists person_with_namespace");
    REQUIRE(sqlite.create_datatable<ns_test::person_with_namespace>(
        ormpp_auto_key{"id"}));
    REQUIRE(sqlite.insert(ns_test::person_with_namespace{0, "tom", 18}) == 1);
    REQUIRE(sqlite.insert(ns_test::person_with_namespace{0, "jerry", 20}) == 1);
    REQUIRE(sqlite.insert(ns_test::person_with_namespace{0, "mike", 22}) == 1);

    auto l = sqlite.select(all)
                 .from<ns_test::person_with_namespace>()
                 .where(col(&ns_test::person_with_namespace::id).param())
                 .collect(2);
    CHECK(l.size() == 1);
    CHECK(l.front().name == "jerry");

    auto l1 = sqlite.select(all)
                  .from<ns_test::person_with_namespace>()
                  .where(col(&ns_test::person_with_namespace::age) > 18)
                  .collect();
    CHECK(l1.size() == 2);

    auto l2 =
        sqlite.select(all).from<ns_test::person_with_namespace>().collect();
    CHECK(l2.size() == 3);
  }
}

#if __cplusplus >= 202002L
TEST_CASE("builder with namespace") {
#ifdef ORMPP_ENABLE_MYSQL
  dbng<mysql> mysql;
  if (mysql.connect(ip, username, password, db)) {
    mysql.execute("drop table if exists person_with_namespace");
    REQUIRE(mysql.create_table<ns_test::person_with_namespace>()
                .auto_increment(col(&ns_test::person_with_namespace::id))
                .not_null(col(&ns_test::person_with_namespace::name),
                          col(&ns_test::person_with_namespace::age))
                .execute());

    REQUIRE(mysql.insert(ns_test::person_with_namespace{0, "tom", 18}) == 1);
    REQUIRE(mysql.update<ns_test::person_with_namespace>()
                .set(col(&ns_test::person_with_namespace::name), "jerry")
                .set(col(&ns_test::person_with_namespace::age), 20)
                .where(col(&ns_test::person_with_namespace::id) == 1)
                .execute() == 1);
    auto vec = mysql.query_s<ns_test::person_with_namespace>("id=1");
    CHECK(vec.size() == 1);
    CHECK(vec.front().name == "jerry");
    CHECK(vec.front().age == 20);

    REQUIRE(mysql.remove<ns_test::person_with_namespace>()
                .where(col(&ns_test::person_with_namespace::id) == 1)
                .execute() == 1);
    CHECK(mysql.query_s<ns_test::person_with_namespace>().empty());
  }
#endif

#ifdef ORMPP_ENABLE_PG
  dbng<postgresql> postgres;
  if (postgres.connect(ip, username, password, db)) {
    postgres.execute("drop table if exists person_with_namespace");
    REQUIRE(postgres.create_table<ns_test::person_with_namespace>()
                .auto_increment(col(&ns_test::person_with_namespace::id))
                .not_null(col(&ns_test::person_with_namespace::name),
                          col(&ns_test::person_with_namespace::age))
                .execute());

    REQUIRE(postgres.insert(ns_test::person_with_namespace{0, "tom", 18}) == 1);
    auto vec = postgres.query_s<ns_test::person_with_namespace>();
    CHECK(vec.size() == 1);
  }
#endif

  dbng<sqlite> sqlite;
#ifdef SQLITE_HAS_CODEC
  if (sqlite.connect(db, password)) {
#else
  if (sqlite.connect(db)) {
#endif
    sqlite.execute("drop table if exists person_with_namespace");
    REQUIRE(sqlite.create_table<ns_test::person_with_namespace>()
                .auto_increment(col(&ns_test::person_with_namespace::id))
                .not_null(col(&ns_test::person_with_namespace::name),
                          col(&ns_test::person_with_namespace::age))
                .default_value(col(&ns_test::person_with_namespace::age), 0)
                .execute());

    REQUIRE(sqlite.insert(ns_test::person_with_namespace{0, "tom", 18}) == 1);
    REQUIRE(sqlite.update<ns_test::person_with_namespace>()
                .set(col(&ns_test::person_with_namespace::name), "jerry")
                .set(col(&ns_test::person_with_namespace::age), 20)
                .where(col(&ns_test::person_with_namespace::id) == 1)
                .execute() == 1);
    auto vec = sqlite.query_s<ns_test::person_with_namespace>("id=1");
    CHECK(vec.size() == 1);
    CHECK(vec.front().name == "jerry");
    CHECK(vec.front().age == 20);

    REQUIRE(sqlite.remove<ns_test::person_with_namespace>()
                .where(col(&ns_test::person_with_namespace::id) == 1)
                .execute() == 1);
    CHECK(sqlite.query_s<ns_test::person_with_namespace>().empty());
  }
}
#endif

TEST_CASE("nested namespace") {
#ifdef ORMPP_ENABLE_MYSQL
  dbng<mysql> mysql;
  if (mysql.connect(ip, username, password, db)) {
    mysql.execute("drop table if exists user_info");
    REQUIRE(mysql.create_datatable<ns_test::nested_ns::inner::user_info>(
        ormpp_auto_key{"id"}));
    REQUIRE(mysql.insert(ns_test::nested_ns::inner::user_info{
                0, "tom", "tom@test.com", 1}) == 1);
    auto vec = mysql.query_s<ns_test::nested_ns::inner::user_info>();
    CHECK(vec.size() == 1);
    CHECK(vec.front().username == "tom");
    CHECK(vec.front().email == "tom@test.com");
    CHECK(vec.front().status == 1);
  }
#endif

#ifdef ORMPP_ENABLE_PG
  dbng<postgresql> postgres;
  if (postgres.connect(ip, username, password, db)) {
    postgres.execute("drop table if exists user_info");
    REQUIRE(postgres.create_datatable<ns_test::nested_ns::inner::user_info>(
        ormpp_auto_key{"id"}));
    REQUIRE(postgres.insert(ns_test::nested_ns::inner::user_info{
                0, "tom", "tom@test.com", 1}) == 1);
    auto vec = postgres.query_s<ns_test::nested_ns::inner::user_info>();
    CHECK(vec.size() == 1);
    CHECK(vec.front().username == "tom");
  }
#endif

  dbng<sqlite> sqlite;
#ifdef SQLITE_HAS_CODEC
  if (sqlite.connect(db, password)) {
#else
  if (sqlite.connect(db)) {
#endif
    sqlite.execute("drop table if exists user_info");
    REQUIRE(sqlite.create_datatable<ns_test::nested_ns::inner::user_info>(
        ormpp_auto_key{"id"}));
    REQUIRE(sqlite.insert(ns_test::nested_ns::inner::user_info{
                0, "tom", "tom@test.com", 1}) == 1);
    auto vec = sqlite.query_s<ns_test::nested_ns::inner::user_info>();
    CHECK(vec.size() == 1);
    CHECK(vec.front().username == "tom");
    CHECK(vec.front().email == "tom@test.com");
    CHECK(vec.front().status == 1);
  }
}

// issue #253: select with string field .in() on PostgreSQL
struct users {
  int id;
  std::string user_id;
  std::string nickname;
  std::string description;
  std::string password;
  std::string phone;
  std::string avatar_id;
};
REGISTER_AUTO_KEY(users, id)

TEST_CASE("issue #253: pg select with string in") {
#ifdef ORMPP_ENABLE_PG
  dbng<postgresql> postgres;
  REQUIRE(postgres.connect(ip, username, password, db));
  postgres.execute("drop table if exists users;");
  REQUIRE(
      postgres.create_datatable<users>(ormpp_auto_key{col_name(&users::id)}));
  REQUIRE(postgres.insert<users>({0, "a", "name_a", "description a", "a",
                                  "18175547579", "2281-fc7cfee4-0002"}) == 1);
  REQUIRE(postgres.insert<users>({0, "b", "name_b", "description b", "b",
                                  "18175547580", "2281-fc7cfee4-0003"}) == 1);

  // This is the exact pattern from issue #253
  std::string user_id = "b";
  auto matched_rows = postgres.select(all)
                          .from<users>()
                          .where(col(&users::user_id).in(user_id))
                          .collect();
  REQUIRE(matched_rows.size() == 1);
  CHECK(matched_rows.front().user_id == "b");
  CHECK(matched_rows.front().nickname == "name_b");
  CHECK(matched_rows.front().phone == "18175547580");

  // select all without where
  auto all_rows = postgres.query_s<users>();
  REQUIRE(all_rows.size() == 2);

  // verify SQL injection is escaped
  std::string evil = "b'); DROP TABLE users;--";
  auto injected = postgres.select(all)
                      .from<users>()
                      .where(col(&users::user_id).in(evil))
                      .collect();
  CHECK(injected.empty());
  // table should still exist after injection attempt
  auto after = postgres.query_s<users>();
  REQUIRE(after.size() == 2);

  postgres.execute("drop table if exists users;");
#endif
}

// ------------------------------------------------------------------
// Thread-safety test for issue #238
// ------------------------------------------------------------------

struct thread_query_person {
  int id;
  std::string name;
  int age;
};

struct thread_conflict_person {
  int id;
  std::string name;
  int age;
};
REGISTER_CONFLICT_KEY(thread_conflict_person, id, name)

TEST_CASE("issue #238: multi-thread concurrent first query") {
  // Use SQLite (no external DB needed) to test thread safety
  dbng<sqlite> sqlite_db;
  if (!sqlite_db.connect(":memory:")) {
    // Skip if SQLite not available
    return;
  }

  constexpr int thread_count = 8;
  std::vector<std::thread> threads;
  std::atomic<int> ready_count{0};
  std::atomic<int> success_count{0};
  std::atomic<int> fail_count{0};
  std::atomic<bool> start{false};

  for (int t = 0; t < thread_count; ++t) {
    threads.emplace_back(
        [&ready_count, &success_count, &fail_count, &start, t]() {
          bool ready_marked = false;
          auto mark_ready = [&ready_count, &ready_marked]() {
            ready_marked = true;
            ready_count.fetch_add(1, std::memory_order_release);
          };

          try {
            dbng<sqlite> db;
            if (!db.connect(":memory:")) {
              mark_ready();
              fail_count.fetch_add(1, std::memory_order_relaxed);
              return;
            }
            db.execute("drop table if exists thread_query_person");
            if (!db.create_datatable<thread_query_person>()) {
              mark_ready();
              fail_count.fetch_add(1, std::memory_order_relaxed);
              return;
            }

            for (int i = 1; i <= 5; ++i) {
              thread_query_person p{
                  t * 100 + i,
                  "t" + std::to_string(t) + "_p" + std::to_string(i), 20 + i};
              if (db.insert(p) != 1) {
                mark_ready();
                fail_count.fetch_add(1, std::memory_order_relaxed);
                return;
              }
            }

            // Synchronize immediately before the first query_s<T>() call. No
            // thread_query_person query is executed before this point.
            mark_ready();
            while (!start.load(std::memory_order_acquire)) {
              std::this_thread::yield();
            }

            auto result = db.query_s<thread_query_person>();
            if (result.size() == 5) {
              success_count.fetch_add(1, std::memory_order_relaxed);
            }
            else {
              fail_count.fetch_add(1, std::memory_order_relaxed);
            }
          } catch (...) {
            if (!ready_marked) {
              mark_ready();
            }
            fail_count.fetch_add(1, std::memory_order_relaxed);
          }
        });
  }

  while (ready_count.load(std::memory_order_acquire) != thread_count) {
    std::this_thread::yield();
  }
  start.store(true, std::memory_order_release);

  for (auto &th : threads) {
    th.join();
  }

  CHECK(fail_count == 0);
  CHECK(success_count == thread_count);

  // --- Test with init_reflection: should also pass ---
  ormpp::init_reflection<thread_query_person>();

  std::vector<std::thread> threads2;
  std::atomic<int> success_count2{0};

  for (int t = 0; t < thread_count; ++t) {
    threads2.emplace_back([&success_count2, t]() {
      dbng<sqlite> db;
      if (!db.connect(":memory:"))
        return;
      db.execute("drop table if exists thread_query_person");
      db.create_datatable<thread_query_person>();

      for (int i = 1; i <= 3; ++i) {
        thread_query_person p{t * 100 + i, "preinit_" + std::to_string(i),
                              30 + i};
        db.insert(p);
      }

      auto result = db.query_s<thread_query_person>();
      if (result.size() == 3) {
        success_count2.fetch_add(1, std::memory_order_relaxed);
      }
    });
  }

  for (auto &th : threads2) {
    th.join();
  }

  CHECK(success_count2 == thread_count);
}

TEST_CASE("issue #238: multi-thread concurrent conflict-key cache") {
  constexpr int thread_count = 16;
  std::vector<std::thread> threads;
  std::atomic<int> ready_count{0};
  std::atomic<int> success_count{0};
  std::atomic<int> fail_count{0};
  std::atomic<bool> start{false};

  for (int t = 0; t < thread_count; ++t) {
    threads.emplace_back([&ready_count, &success_count, &fail_count, &start,
                          t]() {
      ready_count.fetch_add(1, std::memory_order_release);
      while (!start.load(std::memory_order_acquire)) {
        std::this_thread::yield();
      }

      auto check_mysql = []() {
        auto keys =
            ormpp::get_conflict_keys<thread_conflict_person>(DBType::mysql);
        return keys.size() == 2 && keys[0] == "`id`" && keys[1] == "`name`";
      };
      auto check_other = []() {
        auto keys =
            ormpp::get_conflict_keys<thread_conflict_person>(DBType::sqlite);
        return keys.size() == 2 && keys[0] == "id" && keys[1] == "name";
      };

      bool ok = (t % 2 == 0) ? (check_mysql() && check_other())
                             : (check_other() && check_mysql());
      if (ok) {
        success_count.fetch_add(1, std::memory_order_relaxed);
      }
      else {
        fail_count.fetch_add(1, std::memory_order_relaxed);
      }
    });
  }

  while (ready_count.load(std::memory_order_acquire) != thread_count) {
    std::this_thread::yield();
  }
  start.store(true, std::memory_order_release);

  for (auto &th : threads) {
    th.join();
  }

  CHECK(fail_count == 0);
  CHECK(success_count == thread_count);
}
