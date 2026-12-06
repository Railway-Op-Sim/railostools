#include "railostools/metadata.hxx"
#include <filesystem>
#include <stdexcept>

std::string
RailOSTools::Metadata::retrieve_string_(const std::string &key) const {
  return meta_data_[key].value<std::string>().value_or("");
}

template <typename T>
void RailOSTools::Metadata::set_key_value_(const std::string &key,
                                           const T &value) {
  meta_data_.insert_or_assign(key, toml::value{value});
}

std::string RailOSTools::Metadata::name() const {
  return retrieve_string_("name");
}

std::string RailOSTools::Metadata::signal_position() const {
  return retrieve_string_("signal_position");
}

std::string RailOSTools::Metadata::author() const {
  return retrieve_string_("author");
}

std::string RailOSTools::Metadata::description() const {
  return retrieve_string_("description");
}

std::string RailOSTools::Metadata::display_name() const {
  return retrieve_string_("display_name");
}

int RailOSTools::Metadata::year() const {
  return meta_data_["year"].value<int>().value_or(-1);
}

int RailOSTools::Metadata::difficulty() const {
  if (!meta_data_.contains("difficulty")) {
    if (scenarios().has_value()) {
      const std::vector<Scenario> scenarios_{scenarios().value()};
      int average_difficulty_{0};
      for (const RailOSTools::Scenario &scenario_ : scenarios_) {
        average_difficulty_ += scenario_.difficulty.value_or(0);
      }
      if (average_difficulty_ > 0) {
        average_difficulty_ /= scenarios_.size();
        return average_difficulty_;
      }
    }
  }
  return meta_data_["difficulty"].value<int>().value_or(-1);
}

bool RailOSTools::Metadata::factual() const {
  return meta_data_["factual"].value<bool>().value_or(false);
}

std::string RailOSTools::Metadata::country_code() const {
  return retrieve_string_("country_code");
}

std::vector<std::string> RailOSTools::Metadata::contributors() const {
  return retrieve_list_("contributors");
}

semver::version RailOSTools::Metadata::version() const {
  const std::string ver_str_ =
      meta_data_["version"].value<std::string>().value_or("");
  if (ver_str_.empty())
    return semver::version();
  return semver::version(ver_str_);
}

semver::version RailOSTools::Metadata::minimum_required() const {
  const std::string key_ = "minimum_required";
  if (!meta_data_.contains(key_))
    return semver::version{"0.1.0"};
  const std::string ver_str_ =
      meta_data_[key_].value<std::string>().value_or("");
  if (ver_str_.empty())
    return semver::version();
  return semver::version(ver_str_);
}

std::optional<std::filesystem::path> RailOSTools::Metadata::rly_file() const {
  const std::string file_path_{
      meta_data_["rly_file"].value<std::string>().value_or("")};
  if (file_path_.empty())
    return std::nullopt;
  return std::filesystem::path(file_path_);
}

std::vector<std::filesystem::path>
RailOSTools::Metadata::relative_file_paths() const {
  std::vector<std::filesystem::path> out_files_;
  auto ttb_files_{ttb_files().value_or(std::vector<std::filesystem::path>())},
      ssn_files_{ssn_files().value_or(std::vector<std::filesystem::path>())},
      img_files_{img_files().value_or(std::vector<std::filesystem::path>())},
      graphic_files_{
          graphic_files().value_or(std::vector<std::filesystem::path>())},
      doc_files_{doc_files().value_or(std::vector<std::filesystem::path>())},
      rly_files_{std::vector<std::filesystem::path>{}};
  auto rly_file_{rly_file()};
  if (rly_file_.has_value()) {
    rly_files_.push_back(rly_file_.value());
  }
  const auto scenarios_{
      scenarios().value_or(std::vector<RailOSTools::Scenario>())};

  for (const auto &scenario : scenarios_) {
    const auto ttb_files_scenario_{
        scenario.ttb_files.value_or(std::vector<std::filesystem::path>())},
        ssn_files_scenario_{
            scenario.ssn_files.value_or(std::vector<std::filesystem::path>())},
        img_files_scenario_{
            scenario.img_files.value_or(std::vector<std::filesystem::path>())},
        graphic_files_scenario_{scenario.graphic_files.value_or(
            std::vector<std::filesystem::path>())},
        doc_files_scenario_{
            scenario.doc_files.value_or(std::vector<std::filesystem::path>())};
    const auto scenario_rly_file_{rly_file()};
    ttb_files_.insert(ttb_files_.end(), ttb_files_scenario_.begin(),
                      ttb_files_scenario_.end());
    ssn_files_.insert(ssn_files_.end(), ssn_files_scenario_.begin(),
                      ssn_files_scenario_.end());
    img_files_.insert(img_files_.end(), img_files_scenario_.begin(),
                      img_files_scenario_.end());
    graphic_files_.insert(graphic_files_.end(), graphic_files_scenario_.begin(),
                          graphic_files_scenario_.end());
    doc_files_.insert(doc_files_.end(), doc_files_scenario_.begin(),
                      doc_files_scenario_.end());

    if (scenario_rly_file_.has_value()) {
      rly_files_.push_back(scenario_rly_file_.value());
    }
  }

  for (const auto &ttb_file : ttb_files_) {
    out_files_.push_back(std::filesystem::path("Railway/Program_Timetables") /
                         ttb_file);
  }
  for (const auto &ssn_file : ssn_files_) {
    out_files_.push_back(std::filesystem::path("Railway/Sessions") / ssn_file);
  }
  for (const auto &img_file : img_files_) {
    out_files_.push_back(std::filesystem::path("Railway/Images") / img_file);
  }
  for (const auto &rly_file : rly_files_) {
    out_files_.push_back(std::filesystem::path("Railway/Railways") / rly_file);
  }
  for (const auto &graphic_file : graphic_files_) {
    out_files_.push_back(std::filesystem::path("Railway/Graphics") /
                         graphic_file);
  }
  for (const auto &doc_file : doc_files_) {
    out_files_.push_back(std::filesystem::path("Railway/Documents") / doc_file);
  }
  out_files_.push_back(std::filesystem::path("Railway/Metadata") /
                       toml_file().filename());
  return out_files_;
}

std::vector<std::string>
RailOSTools::Metadata::retrieve_list_(const std::string &key) const {
  std::vector<std::string> items_;
  if (!meta_data_.contains(key)) {
    return items_;
  }
  toml::array file_arr_ = *meta_data_.get_as<toml::array>(key);

  for (auto &&elem : file_arr_) {
    items_.push_back(elem.value<std::string>().value_or(""));
  }

  return items_;
}

RailOSTools::Metadata::Metadata(const std::filesystem::path &file_name,
                                bool validate_inputs) {
  toml_file_ = file_name;
  meta_data_ = toml::parse_file(file_name.string());

  if (validate_inputs)
    validate();
}

void RailOSTools::Metadata::validate() {
  const std::vector<std::string> check_excludes_ = {"factual", "country_code",
                                                    "year", "version"};

  for (const std::string &required : MANDATORY_KEYS) {
    if (!meta_data_.contains(required)) {
      throw std::runtime_error("Expected missing key '" + required + "'");
    }
    if (std::find(check_excludes_.begin(), check_excludes_.end(), required) !=
        check_excludes_.end()) {
      continue;
    }
    if (required.find("files") != std::string::npos) {
      if (retrieve_list_(required).empty()) {
        throw std::runtime_error("Required key '" + required +
                                 "' cannot have empty list");
      }
    } else {
      if (retrieve_string_(required).empty()) {
        throw std::runtime_error("Required key '" + required +
                                 "' cannot be empty list");
      }
    }
  }

  if (meta_data_.contains("graphic_files") &&
      !retrieve_list_("graphic_files").empty()) {
    if (!meta_data_.contains("minimum_required")) {
      setMinimumRequired("2.4.0"); // Graphics introduced in v2.4.0
    } else {
      if (minimum_required() < semver::version{"2.4.0"}) {
        setMinimumRequired("2.4.0");
      }
    }
  }

  if (COUNTRY_CODES.count(country_code()) == 0) {
    throw std::runtime_error("Invalid country code '" + country_code() + "'");
  }
}

void RailOSTools::Metadata::add_missing_keys() {
  const std::vector<std::string> list_vals_ = {
      "ttb_files",
      "doc_files",
  };

  const std::vector<std::string> str_vals_ = {
      "rly_file", "author", "release_date", "name", "version", "country_code"};

  for (const std::string &key : list_vals_) {
    if (meta_data_.contains(key))
      continue;
    set_list_(key, {});
  }

  for (const std::string &key : str_vals_) {
    if (meta_data_.contains(key))
      continue;
    set_key_value_(key, "");
  }

  if (!meta_data_.contains("factual"))
    set_key_value_("factual", false);
}

std::optional<std::vector<std::filesystem::path>>
RailOSTools::Metadata::ssn_files() const {
  std::vector<std::filesystem::path> files_;
  if (!meta_data_.contains("ssn_files"))
    return std::nullopt;
  for (const std::string &file : retrieve_list_("ssn_files")) {
    files_.push_back(file);
  }
  return files_;
}

std::optional<std::vector<std::filesystem::path>>
RailOSTools::Metadata::ttb_files() const {
  if (!meta_data_.contains("ttb_files"))
    return std::nullopt;
  std::vector<std::filesystem::path> files_;
  for (const std::string &file : retrieve_list_("ttb_files")) {
    files_.push_back(file);
  }
  return files_;
}

std::optional<std::vector<std::filesystem::path>>
RailOSTools::Metadata::doc_files() const {
  if (!meta_data_.contains("doc_files"))
    return std::nullopt;
  std::vector<std::filesystem::path> files_;
  for (const std::string &file : retrieve_list_("doc_files")) {
    files_.push_back(file);
  }
  return files_;
}

std::optional<std::vector<std::filesystem::path>>
RailOSTools::Metadata::img_files() const {
  if (!meta_data_.contains("img_files"))
    return std::nullopt;
  std::vector<std::filesystem::path> files_;
  for (const std::string &file : retrieve_list_("img_files")) {
    files_.push_back(file);
  }
  return files_;
}

std::optional<std::vector<std::filesystem::path>>
RailOSTools::Metadata::graphic_files() const {
  if (!meta_data_.contains("graphic_files"))
    return std::nullopt;
  std::vector<std::filesystem::path> files_;
  for (const std::string &file : retrieve_list_("graphic_files")) {
    files_.push_back(file);
  }
  return files_;
}

std::optional<std::vector<RailOSTools::Scenario>>
RailOSTools::Metadata::scenarios() const {
  const toml::node *node_ = meta_data_.get("scenario");
  if (!node_)
    return std::nullopt;
  const toml::array *scenarios_ = node_->as_array();
  if (!scenarios_ || !scenarios_->is_array_of_tables()) {
    throw std::runtime_error("'scenario' must be an array of tables.");
  }
  std::vector<RailOSTools::Scenario> out_vec_;
  for (const toml::node &scenario_iter_ : *scenarios_) {
    const toml::table *scenario_table_{scenario_iter_.as_table()};
    if (!scenario_table_)
      continue;
    RailOSTools::Scenario scenario_;
    if (const toml::node *name_node_ = scenario_table_->get("name")) {
      scenario_.name = name_node_->value<std::string>();
    }
    if (const toml::node *difficulty_node_ =
            scenario_table_->get("difficulty")) {
      scenario_.difficulty = difficulty_node_->value<int>();
    }
    if (const toml::node *rly_node_ = scenario_table_->get("rly_file")) {
      if (rly_file().has_value()) {
        throw std::runtime_error(
            "Specifying global and scenario 'rly_file' values is ambiguous.");
      }
      const std::optional<std::string> rly_file_str_{
          rly_node_->value<std::string>()};
      scenario_.rly_file =
          (rly_file_str_.has_value())
              ? std::optional<std::filesystem::path>(rly_file_str_.value())
              : std::nullopt;
    }
    if (const toml::node *ttb_node_ = scenario_table_->get("ttb_files")) {
      if (ttb_files().has_value()) {
        throw std::runtime_error(
            "Specifying global and scenario 'ttb_files' values is ambiguous.");
      }
      const toml::array *ttb_arr_ = ttb_node_->as_array();
      if (!ttb_arr_) {
        throw std::runtime_error("'ttb_files' must be a list.");
      }
      scenario_.ttb_files = std::vector<std::filesystem::path>{};
      auto &ttb_vec_{*scenario_.ttb_files};
      ttb_vec_.reserve(ttb_arr_->size());
      for (const toml::node &ttb_file_ : *ttb_arr_) {
        if (auto val = ttb_file_.value<std::string>()) {
          ttb_vec_.emplace_back(std::move(*val));
        } else {
          throw std::runtime_error("Expected string for timetable file.");
        }
      }
    }
    if (const toml::node *ssn_node_ = scenario_table_->get("ssn_files")) {
      if (ssn_files().has_value()) {
        throw std::runtime_error(
            "Specifying global and scenario 'ssn_files' values is ambiguous.");
      }
      const toml::array *ssn_arr_ = ssn_node_->as_array();
      if (!ssn_arr_) {
        throw std::runtime_error("'ssn_files' must be a list.");
      }
      scenario_.ssn_files = std::vector<std::filesystem::path>{};
      auto &ssn_vec_{*scenario_.ssn_files};
      ssn_vec_.reserve(ssn_arr_->size());
      for (const toml::node &ssn_file_ : *ssn_arr_) {
        if (auto val = ssn_file_.value<std::string>()) {
          ssn_vec_.emplace_back(std::move(*val));
        } else {
          throw std::runtime_error("Expected string for session file.");
        }
      }
    }
    if (const toml::node *img_node_ = scenario_table_->get("img_files")) {
      const toml::array *img_arr_ = img_node_->as_array();
      if (!img_arr_) {
        throw std::runtime_error("'img_files' must be a list.");
      }
      scenario_.img_files = std::vector<std::filesystem::path>{};
      auto &img_vec_{*scenario_.img_files};
      img_vec_.reserve(img_arr_->size());
      for (const toml::node &img_file_ : *img_arr_) {
        if (auto val = img_file_.value<std::string>()) {
          img_vec_.emplace_back(std::move(*val));
        } else {
          throw std::runtime_error("Expected string for image file.");
        }
      }
    }
    if (const toml::node *graphic_node_ =
            scenario_table_->get("graphic_files")) {
      if (graphic_files().has_value()) {
        throw std::runtime_error("Specifying global and scenario "
                                 "'graphic_files' values is ambiguous.");
      }
      const toml::array *graphic_arr_ = graphic_node_->as_array();
      if (!graphic_arr_) {
        throw std::runtime_error("'graphic_files' must be a list.");
      }
      scenario_.graphic_files = std::vector<std::filesystem::path>{};
      auto &graphic_vec_{*scenario_.graphic_files};
      graphic_vec_.reserve(graphic_arr_->size());
      for (const toml::node &graphic_file_ : *graphic_arr_) {
        if (auto val = graphic_file_.value<std::string>()) {
          graphic_vec_.emplace_back(std::move(*val));
        } else {
          throw std::runtime_error("Expected string for image file.");
        }
      }
    }
    if (const toml::node *doc_node_ = scenario_table_->get("doc_files")) {
      const toml::array *doc_arr_ = doc_node_->as_array();
      if (!doc_arr_) {
        throw std::runtime_error("'doc_files' must be a list.");
      }
      scenario_.doc_files = std::vector<std::filesystem::path>{};
      auto &doc_vec_{*scenario_.doc_files};
      doc_vec_.reserve(doc_arr_->size());
      for (const toml::node &doc_file_ : *doc_arr_) {
        if (auto val = doc_file_.value<std::string>()) {
          doc_vec_.emplace_back(std::move(*val));
        } else {
          throw std::runtime_error("Expected string for timetable file.");
        }
      }
    }
    out_vec_.push_back(scenario_);
  }
  return out_vec_;
}

date::year_month_day RailOSTools::Metadata::release_date() const {
  const std::string date_ = retrieve_string_("release_date");
  std::stringstream stream_(date_);
  std::string part_;

  std::vector<int> date_elements_;

  while (std::getline(stream_, part_, '-')) {
    date_elements_.push_back(std::stoi(part_));
  }

  if (date_elements_.size() != 3) {
    throw std::runtime_error("Expected release_date to be in form YYYY-MM-DD");
  }

  const unsigned int month_ = static_cast<unsigned int>(date_elements_[1]);
  const unsigned int day_ = static_cast<unsigned int>(date_elements_[2]);

  return date::year{date_elements_[0]} / date::month{month_} / date::day{day_};
}

void RailOSTools::Metadata::setAuthor(const std::string &author) {
  if (author.empty()) {
    throw std::runtime_error("Key 'author' cannot be empty");
  }
  set_key_value_("author", author);
}

void RailOSTools::Metadata::setSignalPosition(const std::string &position) {
  if (position != "left" && position != "right") {
    throw std::runtime_error(
        "Expected either 'left' or 'right' for 'signal_position' key");
  }
  set_key_value_("signal_position", position);
}

void RailOSTools::Metadata::setFactual(bool is_factual) {
  set_key_value_("factual", is_factual);
}

void RailOSTools::Metadata::setReleaseDate(
    const date::year_month_day &release_date_val) {
  std::stringstream ss;
  ss << release_date_val;
  set_key_value_("release_date", ss.str());
}

void RailOSTools::Metadata::setReleaseNow() {
  auto t = std::time(nullptr);
  auto tm = *std::localtime(&t);
  std::stringstream ss;

  ss << std::put_time(&tm, "%Y-%m-%d");
  set_key_value_("release_date", ss.str());
}

void RailOSTools::Metadata::set_list_(
    const std::string &key, const std::vector<std::string> &list_vals) {
  toml::array out_vals_;

  for (const std::string &val : list_vals) {
    out_vals_.push_back(val);
  }
  meta_data_.insert_or_assign(key, out_vals_);
}

void RailOSTools::Metadata::append_to_list_(const std::string &label,
                                            const std::string &key,
                                            const std::string &value) {
  std::vector<std::string> existing_ = retrieve_list_(key);
  if (std::find(existing_.begin(), existing_.end(), value) != existing_.end()) {
    // Already in the list
    return;
  }
  existing_.push_back(value);
  set_list_(key, existing_);
}

void RailOSTools::Metadata::setContributors(
    const std::vector<std::string> &contributor_list) {
  set_list_("contributors", contributor_list);
}

void RailOSTools::Metadata::setTTBFiles(
    const std::vector<std::string> &ttb_filenames) {
  set_list_("ttb_files", ttb_filenames);
}

void RailOSTools::Metadata::setSSNFiles(
    const std::vector<std::string> &ssn_filenames) {
  set_list_("ssn_files", ssn_filenames);
}

void RailOSTools::Metadata::setImgFiles(
    const std::vector<std::string> &img_filenames) {
  set_list_("img_files", img_filenames);
}

void RailOSTools::Metadata::setGraphicFiles(
    const std::vector<std::string> &graphic_filenames) {
  set_list_("graphic_files", graphic_filenames);
}

void RailOSTools::Metadata::setDocFiles(
    const std::vector<std::string> &doc_filenames) {
  set_list_("doc_files", doc_filenames);
}

void RailOSTools::Metadata::setRLYFile(const std::string &rly_filename) {
  if (rly_filename.empty()) {
    throw std::runtime_error("Key 'rly_file' cannot be empty");
  }
  set_key_value_("rly_file", rly_filename);
}

void RailOSTools::Metadata::setDisplayName(
    const std::string &display_name_val) {
  set_key_value_("display_name", display_name_val);
}

void RailOSTools::Metadata::setName(const std::string &name_val) {
  if (name_val.empty()) {
    throw std::runtime_error("Key 'name' cannot be empty");
  }
  set_key_value_("name", name_val);
}

void RailOSTools::Metadata::setDescription(const std::string &description_val) {
  set_key_value_("description", description_val);
}

void RailOSTools::Metadata::setYear(const int year) {
  if (year < 1900 || year > 9999) {
    throw std::runtime_error("Year must be in range [1999,9999]");
  }
  set_key_value_("year", year);
}

void RailOSTools::Metadata::setDifficulty(const int difficulty_val) {
  if (difficulty_val < 1 || difficulty_val > 5) {
    throw std::runtime_error("Difficulty must be in the range [1, 5]");
  }
  set_key_value_("difficulty", difficulty_val);
}

void RailOSTools::Metadata::addContributor(const std::string &contributor) {
  append_to_list_("Contributor", "contributors", contributor);
}

void RailOSTools::Metadata::addTTBFile(const std::string &ttb_filename) {
  append_to_list_("Timetable file", "ttb_files", ttb_filename);
}

void RailOSTools::Metadata::addSSNFile(const std::string &ssn_filename) {
  append_to_list_("Session file", "ssn_files", ssn_filename);
}

void RailOSTools::Metadata::addImgFile(const std::string &img_filename) {
  append_to_list_("Image file", "img_files", img_filename);
}

void RailOSTools::Metadata::addGraphicFile(
    const std::string &graphic_filename) {
  append_to_list_("Graphic file", "graphic_files", graphic_filename);
}

void RailOSTools::Metadata::addDocFile(const std::string &doc_filename) {
  append_to_list_("Document file", "doc_files", doc_filename);
}

void RailOSTools::Metadata::setCountryCode(
    const std::string &country_code_val) {
  if (COUNTRY_CODES.count(country_code_val) == 0) {
    throw std::runtime_error("Invalid country code '" + country_code_val + "'");
  }
  set_key_value_("country_code", country_code_val);
}

void RailOSTools::Metadata::write(const std::filesystem::path &output_file) {
  std::ofstream outs;
  outs.open(output_file);

  outs << meta_data_ << "\n";

  outs.close();
}

void RailOSTools::Metadata::setVersion(const semver::version &version) {
  set_key_value_("version", semver::to_string(version));
}

void RailOSTools::Metadata::setVersion(const std::string &version) {
  try {
    setVersion(semver::version{version});
  } catch (std::exception &) {
    throw std::runtime_error("Failed to parse version " + version);
  }
}

void RailOSTools::Metadata::setMinimumRequired(const semver::version &version) {
  set_key_value_("minimum_required", semver::to_string(version));
}

void RailOSTools::Metadata::setMinimumRequired(const std::string &version) {
  try {
    setMinimumRequired(semver::version{version});
  } catch (std::exception &) {
    throw std::runtime_error("Failed to parse minimum required version " +
                             version);
  }
}
