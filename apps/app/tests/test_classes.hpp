// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include <QObject>

// The language codes: what a saved preference or a system locale selects.
class LanguageCodesTest : public QObject
{
    Q_OBJECT

private Q_SLOTS:
    void a_preference_saved_by_0_1_0_for_chinese_selects_simplified_chinese();
    void other_codes_are_left_as_they_are();
    void a_locale_selects_its_language();
    void chinese_is_simplified_chinese_only_in_the_simplified_script();
};

// Plain functions of the application's core.
class AddressTest : public QObject
{
    Q_OBJECT

private Q_SLOTS:
    void parses_four_octets();
    void refuses_everything_else();
    void formats_what_it_parses();
    void target_name_is_hardware_id_and_position();
};

// What the engine's notices say.
class NoticeTextTest : public QObject
{
    Q_OBJECT

private Q_SLOTS:
    void names_the_file_and_gives_the_number_its_unit();
    void says_how_a_failed_transfer_ended();
    void leaves_the_rest_as_they_are();
    void every_notice_has_a_sentence_of_its_own();
};

// The lists the window shows.
class ModelsTest : public QObject
{
    Q_OBJECT

private Q_SLOTS:
    void target_model_exposes_what_find_found();
    void event_model_keeps_the_newest_lines();
    void event_model_capacity_is_per_instance();
    void event_model_roles_are_the_ones_the_log_view_reads();
    void configuration_model_replaces_its_rows();
    void load_model_describes_a_load();
    void load_model_keeps_the_operators_ticks();
    void load_model_keeps_ticks_for_loads_that_are_still_there();
    void load_model_shows_the_progress_of_the_ticked_loads();
    void file_model_lists_the_files_of_the_set();
    void download_model_holds_the_operators_names();
    void download_model_ticks_the_targets_list_and_keeps_the_choice();
};

// The operator's controls of a running job (the runner's controller): the abort and the
// deferred choice of files.
class ControlsTest : public QObject
{
    Q_OBJECT

private Q_SLOTS:
    void a_request_and_a_choice_are_posted_and_forgotten();
    void a_choice_the_loader_is_not_waiting_for_is_kept();
};

// The operator's preferences in QSettings.
class SettingsTest : public QObject
{
    Q_OBJECT

private Q_SLOTS:
    void the_defaults_hold_without_a_stored_value();
    void what_is_written_is_read_back();
    void numbers_out_of_range_are_kept_as_they_were();
    void the_first_run_is_complete_only_once();
    void the_target_of_the_last_operation_is_remembered();
};

// The worker's jobs called directly: what the window never asks for, and every way an operation
// can fail to run.
class EngineWorkerTest : public QObject
{
    Q_OBJECT

private Q_SLOTS:
    void an_id_no_directory_can_be_named_after_makes_no_directory();
    void a_download_the_target_denies_leaves_no_directory();
    void a_download_from_a_silent_target_leaves_no_directory();
    void a_download_that_received_a_file_keeps_its_directory();
    void a_download_with_a_wrong_check_value_keeps_the_file_and_is_a_failure();
    void a_download_stopped_with_a_file_in_the_directory_keeps_it();
    void a_request_the_loader_refuses_is_reported_and_leaves_no_directory();
    void a_port_that_cannot_be_opened_is_reported_and_leaves_no_directory();
    void a_network_wait_that_fails_is_reported_and_leaves_no_directory();
    void a_download_directory_that_cannot_be_made_is_reported();
};

// Where a download is written: its numbered directory, and its removal when nothing arrived.
class DownloadDirectoryTest : public QObject
{
    Q_OBJECT

private Q_SLOTS:
    void the_directory_is_named_after_the_target_and_a_number();
    void only_an_id_that_can_name_a_directory_can_be_downloaded_from();
    void a_chain_of_directories_is_made_and_a_directory_is_left_alone();
    void a_chain_says_why_it_could_not_be_made();
    void a_download_directory_takes_the_lowest_free_number();
    void a_number_taken_between_looking_and_making_is_not_an_error();
    void a_download_directory_says_why_it_could_not_be_made();
    void only_an_empty_directory_is_removed();
};

// Finding the file the target asks for in a media set on disk.
class MediaSourceTest : public QObject
{
    Q_OBJECT

private Q_SLOTS:
    void index_maps_the_files_to_their_directories();
    void index_refuses_a_pathname_a_tree_cannot_hold();
    void two_files_of_one_name_are_told_apart_by_their_crc();
    void one_file_of_a_name_is_served_whatever_the_crc();
    void no_such_file_is_not_found();
    void reads_at_offsets_and_gives_back_its_slots();
    void a_file_changed_after_the_check_is_refused();
    void the_whole_set_can_be_verified_before_an_upload();
    void an_index_made_without_the_files_does_not_verify();
    void a_listed_file_that_is_not_in_the_set_is_refused();
};

// Whole jobs through LoaderModel: the engine on its own thread, against the simulated target on
// the fake platform (so no real network is touched and no real time passes).
class LoaderModelTest : public QObject
{
    Q_OBJECT

private Q_SLOTS:
    void init();
    void information_reads_the_configuration();
    void an_operation_leaves_its_record_for_a_pro_tool_to_keep();
    void no_licence_is_named_in_a_record_unless_the_window_gives_one();
    void a_pro_tool_that_holds_the_port_keeps_every_operation_from_starting();
    void a_line_from_outside_the_engine_joins_the_log();
    void find_lists_the_targets();
    void selecting_a_target_fills_the_address();
    void selecting_a_target_exposes_its_properties();
    void a_target_needs_an_address_and_a_name();
    void clearing_a_target_field_restores_its_default();
    void the_first_run_screen_is_shown_until_it_is_passed();
    void the_target_of_the_last_operation_comes_back();
    void a_transfer_says_the_edition_before_anything_else_and_the_receipt_keeps_it();
    void no_stamp_means_no_line_and_a_media_set_read_is_not_stamped();
    void abort_before_the_target_accepts_ends_the_operation();
    void a_second_job_is_refused_while_one_runs();
    void a_failing_host_ends_the_job_with_the_reason();
    void a_failure_surfaces_for_the_dialog();
    void media_set_is_read_from_a_directory();
    void media_set_that_is_not_there_is_reported();
    void the_summary_lists_the_files_with_their_crcs();
    void destroying_the_model_waits_for_the_engine();
    void upload_sends_the_ticked_loads();
    void an_upload_needs_a_target_a_media_set_and_a_tick();
    void a_load_the_target_cannot_read_ends_the_upload();
    void abort_before_the_target_accepts_ends_the_upload();
    void a_set_is_uploadable_only_after_the_check_passes();
    void a_corrupted_set_fails_the_check_and_stays_refused();
    void check_media_set_revalidates_files_changed_on_disk();
    void a_set_edited_after_the_check_is_not_uploaded();
    void an_id_a_download_directory_cannot_be_named_after_is_refused();
    void findings_warn_but_do_not_block_the_upload();
    void with_validate_on_open_off_the_set_waits_for_a_check();
    void the_control_port_flows_into_the_loader();
    void auto_find_runs_before_an_upload_when_no_target_is_selected();
    void auto_find_with_several_targets_starts_nothing();
    void auto_find_with_one_target_that_cannot_be_used_stops_with_a_message();
    void the_last_media_set_is_restored_after_startup();
    void a_missing_last_media_set_is_skipped_quietly();
    void the_log_capacity_preference_is_applied();
    void a_media_defined_download_writes_the_files_into_the_numbered_directory();
    void each_download_gets_the_next_numbered_directory();
    void an_operator_defined_download_takes_the_choice_through_the_gate();
    void choosing_none_of_the_targets_files_cancels_the_download();
    void a_download_with_a_missing_file_ends_as_a_failure();
    void abort_of_a_download_stops_it();
    void a_download_needs_a_target_a_directory_and_files();
    void a_directory_from_a_folder_dialog_is_stored_as_a_path();
    void a_download_refuses_a_name_that_is_not_a_safe_file_name();
    void a_second_job_is_refused_while_a_download_runs();
    void auto_find_runs_before_a_download_when_no_target_is_selected();
    void abort_in_the_middle_of_an_upload_is_confirmed_by_the_target();
    void abort_in_the_middle_of_a_download_is_confirmed_by_the_target();
    void a_changed_target_drops_what_was_observed_against_the_old_one();
    void a_media_set_result_is_not_a_transfer_and_survives_a_changed_target();
    void a_download_result_is_a_transfer_and_a_download_even_when_it_fails();
    void the_real_host_makes_a_download_directory_with_a_non_ascii_name();
    void a_language_switch_reaches_the_result_the_log_and_the_failure_on_show();
};

// Message: a phrase that is translated when it is read.
class MessageTest : public QObject
{
    Q_OBJECT

private Q_SLOTS:
    void verbatim_text_is_never_translated();
    void arguments_replace_the_placeholders_in_one_pass();
    void a_sequence_joins_its_parts();
    void a_count_picks_the_plural_form();
    void the_text_follows_the_installed_translator();
};

// Where a window is put back: the signed coordinate and the reachable title bar.
class WindowStateTest : public QObject
{
    Q_OBJECT

private Q_SLOTS:
    void reads_a_stored_coordinate_as_a_signed_value();
    void wraps_a_coordinate_the_registry_kept_unsigned();
    void falls_back_for_a_value_that_is_no_coordinate();
    void accepts_a_window_whose_title_bar_is_on_a_screen();
    void refuses_a_window_that_barely_touches_a_screen();
    void finds_a_window_on_a_monitor_left_of_the_primary_one();
    void a_title_bar_narrower_than_the_minimum_needs_all_of_itself();
};

// The loader's Pro tools: the list, the buttons of the three roles, and the calls against scripted programs.
class CompanionModelTest : public QObject
{
    Q_OBJECT

private Q_SLOTS:
    void init();
    void a_window_started_through_a_link_looks_beside_its_own_file();
    void a_companion_that_was_found_is_listed_with_its_tools_and_roles();
    void a_community_window_with_nothing_found_shows_and_points_to_nothing();
    void a_window_with_no_key_looks_for_nothing_and_says_nothing();
    void a_role_is_offered_only_when_a_tool_that_was_checked_fills_it();
    void a_companion_that_fails_a_check_is_listed_with_its_reason_and_offers_nothing();
    void keeping_a_record_needs_an_archive_and_then_runs_the_tool();
    void a_key_file_and_a_text_are_handed_to_the_tool_when_there_is_a_key();
    void a_tool_with_no_licence_says_so_and_the_window_offers_the_licence();
    void a_comparison_with_a_baseline_says_matches_or_findings();
    void a_plan_is_checked_and_run_and_holds_the_loaders_port();
    void a_plan_that_is_not_valid_is_not_run_and_the_tools_errors_are_shown();
    void stop_asks_the_tool_to_stop_and_a_second_press_ends_it();
    void a_tool_that_breaks_its_contract_is_said_to_have_done_so();
    void a_changed_file_stops_a_call_with_the_reason_of_the_check();
    void with_a_root_key_the_keys_of_a_companion_come_from_the_list_in_the_users_folder();
    void with_a_root_key_and_no_valid_list_the_companions_say_that_nothing_was_checked();
    void a_list_that_is_older_than_one_seen_before_is_ignored_and_the_window_says_why();
    void a_newer_list_that_names_a_new_key_makes_a_companion_usable_and_one_that_withdraws_a_key_stops_it();
    void a_call_chooses_the_list_again_and_a_withdrawn_key_stops_it();
    void the_record_of_every_operation_is_kept_only_when_that_is_turned_on();
    void the_id_of_a_target_is_suggested_from_its_name();
    void a_model_that_is_destroyed_while_a_tool_runs_ends_it();
    void the_words_follow_a_change_of_language();
};
