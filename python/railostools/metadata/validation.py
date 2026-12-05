import datetime
import json
import pathlib
import typing
from typing import Literal

import pycountry
import pydantic
import semver
import toml
from pydantic import ConfigDict

import railostools.exceptions as railos_exc


def _year_validator(year: int | None, *, auto_assign: bool = True) -> int | None:
    if not year:
        if auto_assign:
            return year
        return None
    if year < 1700:
        raise railos_exc.MetadataError("Expected year value to be > 1700")


def _difficulty_validator(difficulty: int | None) -> int | None:
    if not difficulty:
        return difficulty
    if difficulty < 1 or difficulty > 5:
        raise railos_exc.MetadataError("Difficulty must be in range [1, 5]")
    return difficulty


class Scenario(pydantic.BaseModel):
    name: str | None = pydantic.Field(
        None, description="title of the simulation project"
    )
    rly_file: str | None = pydantic.Field(
        None, description="alternative .rly filename of this scenario"
    )
    ttb_files: list[str] | None = pydantic.Field(
        None, description="alterntive list of timetable .ttb files for this scenario"
    )
    doc_files: list[str] | None = pydantic.Field(
        None,
        description="list of documentation files (.pdf, .md, .txt) specific to this scenario",
    )
    year: int | None = pydantic.Field(
        None, description="year of scenario if different to main project"
    )
    description: str | None = pydantic.Field(
        None, description="a brief line summary of this scenario"
    )
    ssn_files: list[str] | None = pydantic.Field(
        None, description="list of session .ssn files specifically for this scenario"
    )
    img_files: list[str] | None = pydantic.Field(
        None, description="list of image files specifically relating to this scenario"
    )
    graphic_files: list[str] | None = pydantic.Field(
        None, description="list of graphic files specifically relating to this scenario"
    )
    difficulty: int | None = pydantic.Field(
        None, description="estimate of the scenario difficulty"
    )

    model_config = ConfigDict(extra="forbid")

    @pydantic.field_validator("year")
    def validate_year(cls, year: int | None) -> int | None:
        return _year_validator(year, auto_assign=False)

    @pydantic.field_validator("difficulty")
    def validate_difficulty(cls, difficulty: int | None) -> int | None:
        return _difficulty_validator(difficulty)


class Metadata(pydantic.BaseModel):
    schema_version: str = pydantic.Field("2", description="version of metadata schema")
    name: str = pydantic.Field(..., description="title of the simulation project")
    rly_file: str | None = pydantic.Field(
        None, description=".rly filename of the simulation itself"
    )
    ttb_files: list[str] | None = pydantic.Field(
        None, description="list of timetable .ttb. files"
    )
    doc_files: list[str] | None = pydantic.Field(
        None, description="list of documentation files (.pdf, .md, .txt)"
    )
    country_code: str = pydantic.Field(
        ..., description="if factual simulation alpha-2 country code, else FN"
    )
    year: int | None = pydantic.Field(
        None, description="year simulation takes place if applicable"
    )
    factual: bool = pydantic.Field(
        ..., description="is the simulation based on a real or fictional network"
    )
    author: str = pydantic.Field(
        ..., description="leading developer/author (must match RailOS site author name)"
    )
    version: str = pydantic.Field(
        ..., description="semantic version of the form MAJOR.MINOR.PATCH"
    )
    release_date: str = pydantic.Field(
        ..., description="release date in the form YYYY-MM-DD"
    )
    display_name: str | None = pydantic.Field(
        None,
        description="alternative name (name that would be used for display purposes)",
    )
    description: str | None = pydantic.Field(
        None, description="a brief line summary of the project"
    )
    ssn_files: list[str] | None = pydantic.Field(
        None, description="list of session .ssn files"
    )
    img_files: list[str] | None = pydantic.Field(
        None, description="list of image files"
    )
    graphic_files: list[str] | None = pydantic.Field(
        None, description="list of graphic files"
    )
    difficulty: int | None = pydantic.Field(
        None, description="estimate of the simulation difficulty"
    )
    contributors: list[str] | None = pydantic.Field(
        None,
        description="other contributing authors as list (must match RailOS site author names)",
    )
    minimum_required: str | None = pydantic.Field(
        None, description="minimum required RailOS version"
    )
    signal_position: Literal["left", "right"] = "left"
    scenarios: list[Scenario] | None = pydantic.Field(
        None,
        description="If applicable, sub-simulations (scenarios) for this project.",
        alias="scenario",
    )

    model_config = ConfigDict(extra="forbid")

    @pydantic.model_validator(mode="after")
    def check_mandatory_files(self) -> typing.Self:
        """Check required files are provided.

        User now has choice of globally specifying these keys at the top level,
        or specifying values for each in each scenario.
        """
        if not self.rly_file and not all(
            scenario.rly_file for scenario in self.scenarios or []
        ):
            raise ValueError(
                "A value must either be provided for address 'rly_file' or all members of 'scenario.rly_file'."
            )
        if not self.ttb_files and not all(
            scenario.ttb_files for scenario in self.scenarios or []
        ):
            raise ValueError(
                "A value must either be provided for address 'ttb_files' or all members of 'scenario.ttb_files'."
            )
        if not self.doc_files and not all(
            scenario.doc_files for scenario in self.scenarios or []
        ):
            raise ValueError(
                "A value must either be provided for address 'doc_files' or all members of 'scenario.doc_files'."
            )
        return self

    @pydantic.model_validator(mode="before")
    def check_schema_version(
        cls, values: dict[str, typing.Any]
    ) -> dict[str, typing.Any]:
        """Verify correct schema version."""
        if (_schema_version := values.get("schema_version", "1")) != "2" and values.get(
            "scenarios"
        ):
            raise ValueError(
                f"Key 'scenarios' is supported in metadata schema v{_schema_version}"
            )
        return values

    @pydantic.field_validator("year")
    def validate_year(cls, year: int | None) -> int | None:
        return _year_validator(year)

    @pydantic.field_validator("difficulty")
    def validate_difficulty(cls, difficulty: int | None) -> int | None:
        return _difficulty_validator(difficulty)

    @pydantic.field_validator("country_code")
    def validate_country_code(cls, country_code) -> str:
        country_code = country_code.upper()
        _alpha_2 = [i.alpha_2 for i in pycountry.countries]
        if country_code == "FN" or country_code in _alpha_2:
            return country_code
        raise railos_exc.MetadataError(f"Invalid country code '{country_code}'")

    @pydantic.field_validator("release_date")
    def validate_release_date(cls, release_date: str) -> datetime.date:
        try:
            return datetime.datetime.strptime(release_date, "%Y-%m-%d")
        except ValueError as e:
            raise railos_exc.MetadataError(
                "Expected 'release_date' in the form 'YYYY-MM-DD'"
            ) from e

    @pydantic.field_validator("version", "minimum_required", check_fields=False)
    def validate_version(cls, version: str) -> str:
        try:
            semver.VersionInfo.parse(version)
        except ValueError as e:
            raise railos_exc.MetadataError(
                f"Invalid semantic version '{version}'"
            ) from e
        return version

    @typing.override
    def __str__(self) -> str:
        return json.dumps(self.__dict__, indent=2)

    def write(self, outfile_name: str | pathlib.Path) -> str:
        """Write to output file"""
        if pathlib.Path(outfile_name).suffix != ".toml":
            raise railos_exc.IOError(
                "Invalid filename for metadata file, expected TOML file"
            )
        return toml.dump(self.__dict__, open(outfile_name, "w"))


def validate(input_file: str | pathlib.Path) -> Metadata:
    return Metadata(**toml.load(input_file))
