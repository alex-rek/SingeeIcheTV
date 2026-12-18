

# Аккаунты / Accounts  (AccountSettingsPresenter)

```java
{
        mMediaServiceManager.loadAccounts(this::fetchImagesAndShowDialog);
    }
```


# Язык и страна  (LanguageSettingsPresenter)

```java
{
        AppDialogPresenter settingsPresenter = AppDialogPresenter.instance(getContext());
        appendLanguageCategory(settingsPresenter);
        appendCountryCategory(settingsPresenter);
        settingsPresenter.showDialog(getContext().getString(R.string.settings_language_country), mOnFinish);
    }
```

## appendLanguageCategory
kinds: appendRadioCategory
- `dialog_select_language` = Язык / Language

## appendCountryCategory
kinds: appendRadioCategory
- `dialog_select_country` = Страна / Country


# Общие  (GeneralSettingsPresenter)

```java
{
        AppDialogPresenter settingsPresenter = AppDialogPresenter.instance(getContext());
        appendBootToSection(settingsPresenter);
        appendEnabledSections(settingsPresenter);
        appendContextMenuItemsCategory(settingsPresenter);
        appendHideContent(settingsPresenter);
        appendAppExitCategory(settingsPresenter);
        appendBackgroundPlaybackCategory(settingsPresenter);
        appendScreenDimmingCategory(settingsPresenter);
        appendKeyRemappingCategory(settingsPresenter);
        appendNetworkCategory(settingsPresenter);
        appendHistoryCategory(settingsPresenter);
        appendMiscCategory(settingsPresenter);
        settingsPresenter.showDialog(getContext().getString(R.string.settings_general), mOnFinish);
    }
```

## appendBootToSection
kinds: appendRadioCategory
- `boot_to_section` = Загружаться в раздел / Boot to section

## appendEnabledSections
kinds: appendCheckedCategory
- `side_panel_sections` = Настроить разделы / Set-up sections

## appendContextMenuItemsCategory
kinds: appendCheckedCategory
- `context_menu` = Контекстное меню / Context menu

## appendHideContent
kinds: appendCheckedCategory
- `hide_shorts_everywhere` = Скрывать shorts повсюду / Hide shorts everywhere
- `hide_mixes` = Скрывать Миксы / Hide Mixes
- `hide_watched_from_watch_later` = Удалять просмотренные видео из плейлиста Смотреть позже / Remove watched videos from Watch later playlist
- `hide_watched_from_home` = Скрывать просмотренные видео из Домашнего раздела / Hide watched videos from Home
- `hide_watched_from_subscriptions` = Скрывать просмотренные видео из Подписок / Hide watched videos from Subscriptions
- `hide_watched_from_notifications` = Скрывать просмотренные видео из Уведомлений / Hide watched videos from Notifications
- `hide_shorts` = Скрывать shorts из Подписок / Hide shorts from Subscriptions
- `hide_shorts_from_search` = Скрывать shorts из Поиска / Hide shorts from the search result
- `hide_shorts_from_home` = Скрывать shorts с Главной / Hide shorts from Home
- `hide_shorts_channel` = Скрывать shorts на канале / Hide shorts from a channel
- `hide_shorts_from_history` = Скрывать shorts из Истории / Hide shorts from History
- `hide_shorts_from_trending` = Скрывать shorts из Трендов / Hide shorts from Trending
- `hide_streams` = Скрывать прямые трансляции из Подписок / Hide streams from Subscriptions
- `hide_upcoming` = Скрывать анонсы из Подписок / Hide upcoming from Subscriptions
- `hide_upcoming_home` = Скрывать анонсы из Главного раздела / Hide upcoming from Home
- `hide_upcoming_channel` = Скрывать анонсы на Канале / Hide upcoming from Channel
- `hide_unwanted_content` = Скрывать содержимое / Hide content

## appendAppExitCategory
kinds: appendRadioCategory
- `app_exit_none` = Не выходить / Don't exit
- `app_double_back_exit` = Двойное назад / Double back
- `app_single_back_exit` = Одинарное назад / Single back
- `app_exit_shortcut` = Выход из приложения / Exit from the app

## appendBackgroundPlaybackCategory
kinds: appendRadioCategory

## appendScreenDimmingCategory
kinds: appendSingleButton
- `screen_dimming` = Затемнение экрана / Screen dimming
- `screen_dimming_amount` = Степень затемнения экрана / Screen dimming amount
- `option_never` = Никогда / Never
- `ui_hide_timeout_sec` = %s сек. / %s sec
- `screen_dimming_timeout_min` = %s мин. / %s min
- `screen_dimming_timeout` = Тайм-аут затемнения экрана / Screen dimming timeout

## appendKeyRemappingCategory
kinds: appendCheckedCategory
- `player_quick_skip_chapters` = Следующий эпизод по кнопке Вверх / Next chapter with Up button
- `player_toggle_speed` = Включение/выключение скорости / Toggle speed on/off
- `player_quick_shorts_skip_alt` = Переключать shorts кнопками вверх/вниз / Skip Shorts with up/down buttons
- `player_quick_shorts_skip` = Переключать shorts кнопками лево/право / Skip Shorts with left/right buttons
- `player_quick_skip_videos_alt` = Переключать обычные видео кнопками вверх/вниз / Skip regular videos with up/down buttons
- `player_quick_skip_videos` = Переключать обычные видео кнопками лево/право / Skip regular videos with left/right buttons
- `key_remapping` = Переопределение клавиш / Key remapping

## appendNetworkCategory
kinds: appendSingleButton
- `network_settings` = Настройки сети / Network settings
- `disable_network_error_fixing` = Отключить автоматическое исправление сетевых ошибок / Disable automatic network error fixing
- `disable_network_error_fixing_desc` = Возможно, вам нужно включить эту опцию, если вы используете VPN / You probably need to enable this option if you're using a VPN
- `enable_web_proxy` = Использовать веб-прокси / Use Web Proxy
- `enable_conscrypt` = Включить Conscrypt / Enable Conscrypt
- `enable_conscrypt_desc` = Улучшает совместимость HTTPS, TLS и VPN на некоторых устройствах, но иногда может вызывать проблемы с воспроизведением или замедление сети / Improves HTTPS, TLS, and VPN compatibility on some devices, but may occasionally cause playback issues or slower network performance
- `default_option` = По умолчанию / Default
- `prefer_ipv4_desc` = Можеть исправить случаи, когда приложение вообще не работает. Внимание. На некоторых устройствах могут быть вылеты приложения (особенно на Android 8 и приставке Dune HD) / Could fix situations when the app isn't working at all. Note. May cause hangs and crashes (especially on Android 8 devices or Dune HD)
- `preferred_dns` = Предпочитаемый DNS / Preferred DNS

## appendHistoryCategory
kinds: appendRadioCategory
- `auto_history` = Auto (использовать настройки аккаунта) / Auto (use account settings)
- `enable_history` = Включить историю / Enable history
- `disable_history` = Отключить историю / Disable history
- `header_history` = История / History

## appendMiscCategory
kinds: appendCheckedCategory
- `disable_screensaver` = Отключить скринсейвер / Disable screensaver
- `multi_profiles` = Использовать раздельные настройки для каждого аккаунта / Use separate settings per each account
- `protect_settings_with_password` = Защитить все настройки паролем / Protect all settings with password
- `enable_master_password` = Включить мастер-пароль / Enable master password
- `child_mode` = Детский режим / Child mode
- `child_mode_desc` = В этом режиме пользователь не может использовать поиск или просматривать предлагаемый контент. Настройки будут под паролем. / In this mode, the user can't use search or see any suggested content. The settings page will be password protected.
- `lost_setting_warning` = Настройки приложения будут изменены. Убедитесь, что вы создали резервную копию настроек. / The app settings will be changed. Make sure that you created a backup of the settings.
- `disable_ok_long_press` = Не обрабатывать долгое удержание кнопки ОК / Disable OK button long press
- `disable_ok_long_press_desc` = Предназначено для глючных пультов, где кнопка OK не работает должным образом / Intended for buggy controllers where OK button does not function properly
- `player_exit_shortcut` = Выход из плеера / Exit from the player
- `app_double_back_exit` = Двойное назад / Double back
- `search_exit_shortcut` = Выход из поиска / Exit from the search
- `return_to_launcher` = Возвращаться в лаунчер из ATV каналов/поиска / Return to the launcher from ATV channels/search
- `remember_position_subscriptions` = Запоминать последнюю просмотренную позицию в Подписках / Remember last viewed position in Subscriptions
- `remember_position_pinned` = Запоминать последнюю просмотренную позицию в закрепленных плейлистах / Remember last viewed position in the pinned playlists
- `select_channel_section` = Открывать соответствующий раздел при запуске приложения с каналов ATV. / Open corresponding section when the app launched from ATV Channels
- `player_other` = Разное / Misc


# Главный экран (UI)  (MainUISettingsPresenter)

```java
{
        AppDialogPresenter settingsPresenter = AppDialogPresenter.instance(getContext());
        appendTopButtonsCategory(settingsPresenter);
        appendColorScheme(settingsPresenter);
        if (Build.VERSION.SDK_INT > 19) {
            appendCardTextScrollSpeed(settingsPresenter);
        }
        appendCardPreviews(settingsPresenter);
        appendCardStyle(settingsPresenter);
        appendThumbSource(settingsPresenter);
        //appendCardTitleLines(settingsPresenter);
        appendChannelSortingCategory(settingsPresenter);
        //appendPlaylistsCategoryStyle(settingsPresenter);
        appendScaleUI(settingsPresenter);
        if (Build.VERSION.SDK_INT > 19) {
            appendVideoGridScale(settingsPresenter);
        }
        //appendTimeFormatCategory(settingsPresenter);
        appendMiscCategory(settingsPresenter);
        settingsPresenter.showDialog(getContext().getString(R.string.dialog_main_ui), mOnFinish);
    }
```

## appendTopButtonsCategory
kinds: appendCheckedCategory
- `settings_search` = Поиск / Search
- `settings_language_country` = Язык/Страна / Language/Country
- `settings_accounts` = Аккаунты / Accounts
- `various_buttons` = Кнопки в верхней части главного окна / Buttons at the top of the main window

## appendColorScheme
kinds: appendRadioCategory
- `color_scheme` = Цветовая схема / Color scheme

## appendCardTextScrollSpeed
kinds: appendRadioCategory
- `card_text_scroll_factor` = Скорость прокрутки текста карточки / Card text scroll speed

## appendCardPreviews
kinds: appendRadioCategory
- `option_disabled` = Отключено / Disabled
- `card_preview_full` = Видео со звуком / Video with sound
- `card_preview_muted` = Видео без звука / Video without sound
- `card_preview` = Предпросмотр карточки / Card preview

## appendCardStyle
kinds: appendCheckedCategory
- `card_multiline_title` = Несколько строк в заголовках / Multiline titles
- `card_multiline_subtitle` = Несколько строк в подзаголовках / Multiline subtitles
- `card_auto_scrolled_title` = Прокручивать обрезанный заголовок / Auto-scroll cropped title
- `card_unlocalized_titles` = Не переводить названия видео / Unlocalized video titles
- `rounded_card_corners` = Скруглённые углы карточек / Rounded card corners
- `cards_style` = Стиль карточек / Cards style

## appendThumbSource
kinds: appendRadioCategory
- `thumb_quality_default` = По умолчанию / Default
- `thumb_quality_start` = Начало видео / Start of the video
- `thumb_quality_middle` = Середина видео / Middle of the video
- `thumb_quality_end` = Конец видео / End of the video
- `card_content` = Откуда брать миниатюры карточек / Where to grab card thumbnails

## [OFF] appendCardTitleLines
kinds: appendRadioCategory
- `card_title_lines_num` = Количество строк в карточках / Card title lines num

## appendChannelSortingCategory
kinds: appendRadioCategory
- `sorting_last_viewed` = Последние просмотренные / Last viewed
- `sorting_alphabetically` = По алфавиту / Alphabetically
- `sorting_by_new_content` = Новый контент / New content
- `channels_section_sorting` = Сортировка раздела Каналы / Channels section sorting

## [OFF] appendPlaylistsCategoryStyle
kinds: appendRadioCategory
- `playlists_style_grid` = Сетка / Grid
- `playlists_style_rows` = Строки / Rows
- `playlists_style` = Стиль раздела Плейлисты / Playlists section style

## appendScaleUI
kinds: appendRadioCategory
- `scale_ui` = Масштаб интерфейса / UI scale

## appendVideoGridScale
kinds: appendRadioCategory
- `video_grid_scale` = Масштаб сетки роликов / Video grid scale

## [OFF] appendTimeFormatCategory
kinds: appendRadioCategory
- `time_format_24` = 24 часа / 24 hours
- `time_format_12` = 12 часов (AM/PM) / 12 hours (AM/PM)
- `time_format` = Формат времени / Time format

## appendMiscCategory
kinds: appendCheckedCategory
- `card_unlocalized_titles` = Не переводить названия видео / Unlocalized video titles
- `time_format_24` = 24 часа / 24 hours
- `time_format` = Формат времени / Time format
- `app_corner_clock` = Главная страница: часы в правом верхнем углу / Home: top right corner clock
- `player_corner_clock` = Плеер: часы в правом верхнем углу / Player: top right corner clock
- `player_corner_ending_time` = Плеер: время окончания в правом верхнем углу / Player: top right corner ending time
- `channels_old_look` = Вернуть старый вид раздела Каналы / Old look of Channels section
- `fullscreen_mode` = Полноэкранный режим (без системных панелей) / Fullscreen mode (without system bars)
- `pinned_channel_rows` = Отображать закрепленный канал в виде строк / Show pinned channel as rows
- `playlists_rows` = Отображать раздел Плейлисты в виде строк / Show Playlists section as rows
- `channels_filter` = Показывать поле Фильтровать каналы в разделе Каналы / Show Filter channels field inside Channels section
- `channel_search_bar` = Панель поиска на странице канала / Search bar inside the Channel page
- `channels_auto_load` = Автоматически загружать содержимое раздела Каналы / Auto load Channels section content
- `player_other` = Разное / Misc


# Плеер  (PlayerSettingsPresenter)

```java
{
        AppDialogPresenter settingsPresenter = AppDialogPresenter.instance(getContext());
        appendPlaybackModeCategory(settingsPresenter);
        appendVideoPresetsCategory(settingsPresenter);
        appendPlayerButtonsCategory(settingsPresenter);
        //appendNetworkEngineCategory(settingsPresenter);
        appendVideoBufferCategory(settingsPresenter);
        appendVideoZoomCategory(settingsPresenter);
        appendVideoSpeedCategory(settingsPresenter);
        appendAudioLanguageCategory(settingsPresenter);
        appendAudioDelayCategory(settingsPresenter);
        appendMasterVolumeCategory(settingsPresenter);
        appendOKButtonCategory(settingsPresenter);
        appendUIAutoHideCategory(settingsPresenter);
        appendSeekTypeCategory(settingsPresenter);
        appendSeekingPreviewCategory(settingsPresenter);
        AppDialogUtil.appendSeekIntervalDialogItems(getContext(), settingsPresenter, mPlayerData, false);
        //appendRememberSpeedCategory(settingsPresenter);
        //appendScreenOffTimeoutCategory(settingsPresenter);
        appendEndingTimeCategory(settingsPresenter);
        appendPixelRatioCategory(settingsPresenter);
        //appendPlayerExitCategory(settingsPresenter);
        appendSleepTimerCategory(settingsPresenter);
        appendMiscCategory(settingsPresenter);
        appendDeveloperCategory(settingsPresenter);
        settingsPresenter.showDialog(getContext().getString(R.string.settings_player), mOnFinish);
    }
```

## appendPlaybackModeCategory
kinds: appendCategory

## appendVideoPresetsCategory
kinds: appendCategory

## appendPlayerButtonsCategory
kinds: appendCheckedCategory
- `auto_frame_rate` = Auto Frame Rate
- `action_sound_off` = Без звука / Mute
- `video_rotate` = Вращать / Rotate
- `video_flip` = Отразить / Flip (mirror)
- `open_chat` = Чат/Комментарии / Chat/Comments
- `content_block_provider` = ?content_block_provider
- `seek_interval` = Интервал перемотки / Seek interval
- `share_link` = Поделиться ссылкой / Share link
- `action_video_info` = Описание видео / Video description
- `action_debug_info` = Отладочная информация / Debug info
- `action_playback_queue` = Очередь воспроизведения / Playback queue
- `screen_dimming` = Затемнение экрана / Screen dimming
- `action_video_zoom` = Видео зум / Video zoom
- `action_channel` = Открыть канал / Open channel
- `action_search` = Поиск / Search
- `run_in_background` = Фоновое воспроизведение / Background playback
- `action_video_speed` = Скорость видео / Video speed
- `action_subtitles` = Субтитры / Subtitles
- `action_subscribe` = Подписаться / Subscribe
- `action_like` = Нравится / Like
- `action_dislike` = Не нравится / Dislike
- `action_playlist_add` = Добавить в плейлист / Add to playlist
- `action_play_pause` = Воспроизведение/Пауза / Play/Pause
- `action_repeat_mode` = Режим воспроизведения / Playback mode
- `action_next` = Следующее видео / Next video
- `action_previous` = Предыдущее видео / Previous video
- `playback_settings` = Расширенные настройки воспроизведения / Advanced playback settings
- `player_buttons` = Настроить кнопки плеера / Setup player buttons

## [OFF] appendNetworkEngineCategory
kinds: appendCategory

## appendVideoBufferCategory
kinds: appendCategory

## appendVideoZoomCategory
kinds: appendCategory

## appendVideoSpeedCategory
kinds: appendSingleButton, appendCategory
- `video_speed` = Скорость видео / Video speed
- `player_remember_speed_none` = Не запоминать / None
- `player_remember_speed_all` = Одинаковая скорость на всех видео / Same on all videos
- `player_remember_speed_each` = На каждом видео своя скорость / Per each video
- `player_speed_per_channel` = Для каждого канала / Per each channel
- `player_remember_speed` = Запоминать скорость / Remember speed
- `player_long_speed_list` = Длинный список скоростей / Long speed list
- `player_extra_long_speed_list` = Очень длинный список скоростей / Extra long speed list
- `player_other` = Разное / Misc

## appendAudioLanguageCategory
kinds: appendCategory

## appendAudioDelayCategory
kinds: appendCategory

## appendMasterVolumeCategory
kinds: appendCategory

## appendOKButtonCategory
kinds: appendRadioCategory
- `player_only_ui` = Только интерфейс / Only UI
- `player_ui_and_pause` = Интерфейс и пауза / UI and pause
- `player_only_pause` = Только пауза / Only pause
- `player_toggle_speed` = Включение/выключение скорости / Toggle speed on/off
- `player_ok_button_behavior` = Поведение кнопки OK / OK button behavior

## appendUIAutoHideCategory
kinds: appendRadioCategory
- `option_never` = Никогда / Never
- `ui_hide_timeout_sec` = %s сек. / %s sec
- `player_ui_hide_behavior` = Скрывать интерфейс / Auto-hide UI

## appendSeekTypeCategory
kinds: appendRadioCategory
- `player_seek_regular` = Обычное / Regular
- `player_seek_confirmation_pause` = С подтверждением (пауза во время перемотки) / With confirmation (pause while seeking)
- `player_seek_confirmation_play` = С подтверждением (играть во время перемотки) / With confirmation (play while seeking)
- `player_seek_type` = Поведение перемотки / Seek behavior

## appendSeekingPreviewCategory
kinds: appendRadioCategory
- `player_seek_preview_none` = Отключено / Disabled
- `player_seek_preview_single` = Один кадр / Single frame
- `player_seek_preview_carousel_slow` = Карусель (медленно, по ключевым кадрам) / Carousel (slow, by keyframes)
- `player_seek_preview_carousel_fast` = Карусель (быстро, не точные превью) / Carousel (fast, not precise preview)
- `player_seek_preview` = Предпросмотр при перемотке / Preview while seeking

## appendSeekIntervalDialogItems
kinds: appendRadioCategory
- `seek_interval_sec` = %s сек / %s sec
- `player_seek_preview_carousel_slow` = Карусель (медленно, по ключевым кадрам) / Carousel (slow, by keyframes)
- `seek_interval` = Интервал перемотки / Seek interval

## [OFF] appendRememberSpeedCategory
kinds: appendRadioCategory
- `player_remember_speed_none` = Не запоминать / None
- `player_remember_speed_all` = Одинаковая скорость на всех видео / Same on all videos
- `player_remember_speed_each` = На каждом видео своя скорость / Per each video
- `player_speed_per_channel` = Для каждого канала / Per each channel
- `player_remember_speed` = Запоминать скорость / Remember speed

## [OFF] appendScreenOffTimeoutCategory
kinds: appendRadioCategory
- `option_never` = Никогда / Never
- `ui_hide_timeout_sec` = %s сек. / %s sec
- `screen_dimming_timeout_min` = %s мин. / %s min
- `screen_dimming_timeout` = Тайм-аут затемнения экрана / Screen dimming timeout

## appendEndingTimeCategory
kinds: appendRadioCategory
- `option_disabled` = Отключено / Disabled
- `player_show_remaining_time` = Отображать оставшееся время в панели управления / Show remaining time in controls bar
- `player_show_ending_time` = Отображать время окончания в панели управления / Show ending time in controls bar

## appendPixelRatioCategory
kinds: appendRadioCategory
- `player_pixel_ratio` = Соотношение сторон пикселя / Pixel ratio

## [OFF] appendPlayerExitCategory
kinds: appendRadioCategory
- `app_double_back_exit` = Двойное назад / Double back
- `app_single_back_exit` = Одинарное назад / Single back
- `player_exit_shortcut` = Выход из плеера / Exit from the player

## appendSleepTimerCategory
kinds: appendCategory
- `player_sleep_timer` = Таймер сна / Sleep timer
- `option_disabled` = Отключено / Disabled

## appendMiscCategory
kinds: appendCheckedCategory
- `live_edge` = Не отставать от прямого эфира / Keep up with live
- `suggestions_horizontally_scrolled` = Горизонтально прокручиваемые рекомендации / Horizontally scrolled Suggestions
- `dont_resize_video_to_fit_dialog` = Не изменять размер видео в соответствии с диалогом / Don't resize video to fit dialog
- `player_audio_focus` = Аудиофокус (пауза, если обнаружены другие плееры) / Audio focus (pause if other players detected)
- `player_auto_volume` = Автоматическое управление громкостью / Auto volume adjustment
- `player_time_stretching` = Растяжение аудио во времени / Audio time stretching
- `player_time_stretching_desc` = Сохраняет естественное звучание голоса при изменении скорости. Может значительно снизить производительность на некоторых устройствах. / Keeps voice natural when changing speed. May significantly reduce performance on some devices.
- `player_section_playlist` = Использовать содержимое текущего раздела в качестве плейлиста / Use current section contents as a playlist
- `player_chapter_notification2` = Перейти к следующему эпизоду, нажав на уведомление / Switch to the next chapter by clicking on the notification
- `search_background_playback` = Фоновое воспроизведение при поиске/просмотре канала / Background play while searching/browsing a channel
- `player_exit_shortcut` = Выход из плеера / Exit from the player
- `app_double_back_exit` = Двойное назад / Double back
- `player_loop_shorts` = Зацикливать shorts / Loop Shorts
- `place_chat_left` = Разместить чат слева / Place chat to the left
- `place_comments_left` = Разместить комментарии слева / Place comments to the left
- `player_disable_suggestions` = Отключить рекомендации / Disable suggestions
- `player_number_key_seek` = Перематывать цифровыми клавишами / Seek with number keys
- `app_corner_clock` = Главная страница: часы в правом верхнем углу / Home: top right corner clock
- `player_corner_clock` = Плеер: часы в правом верхнем углу / Player: top right corner clock
- `player_corner_ending_time` = Плеер: время окончания в правом верхнем углу / Player: top right corner ending time
- `remember_position_of_live_videos` = Запоминать позицию прямых трансляций / Remember live stream position
- `remember_position_of_short_videos` = Запоминать позицию коротких видео (менее 5 мин) / Remember position of short videos (less than 5 min)
- `player_speed_button_old_behavior` = Вернуть старое поведение кнопки скорость / Revert old behavior of the speed button
- `player_show_clock` = Отображать часы в панели управления / Show clock in controls bar
- `player_show_quality_info` = Отображать информацию о качестве видео в панели управления / Show quality info in the controls bar
- `player_show_quality_info_bitrate` = Добавлять битрейт к информации о качестве видео / Add bitrate into the quality info
- `player_global_focus` = Синхронизировать фокус между рядами кнопок плеера / Sync focus between player button rows
- `player_global_focus_desc` = Эта функция влияет на то, какая кнопка проигрывателя получит фокус при навигации между рядами кнопок проигрывателя / This feature affects which player button will receive focus when navigating between player button rows
- `player_ui_on_next` = Показывать интерфейс при переходе на следующее видео / Show player UI when switching to the next video
- `player_ui_animations` = Включить анимацию интерфейса плеера / Enable player UI animations
- `player_likes_count` = Отображать количество лайков/дислайков / Show likes/dislikes count
- `player_show_tooltips` = Показать подсказки для кнопок / Show button tooltips
- `long_press_for_options` = ДЛИТЕЛЬНОЕ НАЖАТИЕ ДЛЯ ОПЦИЙ / LONG PRESS FOR OPTIONS
- `player_button_long_click` = Короткое нажатие на кнопку для быстрого действия и длинное для диалога настроек / Long press this button for additional options
- `real_channel_icon` = Показать иконку на кнопке канала / Show icon on the channel button
- `queue_respects_playback_mode` = Очередь учитывает режим воспроизведения / Queue respects playback mode
- `player_other` = Разное / Misc

## appendDeveloperCategory
kinds: appendCheckedCategory
- `prefer_sabr_live` = Прямые трансляции SABR / SABR live streams
- `prefer_sabr_live_desc` = Экспериментальные прямые трансляции SABR. Включайте, только если возникают проблемы с обычными прямыми трансляциями. / Experimental SABR live streams. Enable only if you have trouble with regular live streams.
- `playback_notifications_fix` = Отключить уведомления о воспроизведении / Disable playback notifications
- `playback_notifications_fix_desc` = Скрывает уведомление о смене воспроизводимого трека. Может быть полезным на прошивках на базе AOSP. / Hides track change notifications. Could be useful on AOSP-based firmware.
- `disable_network_error_fixing` = Отключить автоматическое исправление сетевых ошибок / Disable automatic network error fixing
- `disable_network_error_fixing_desc` = Возможно, вам нужно включить эту опцию, если вы используете VPN / You probably need to enable this option if you're using a VPN
- `oculus_quest_fix` = Исправлять Oculus Quest / Oculus Quest fix
- `prefer_ipv4` = Предпочитать IPv4 DNS / Prefer IPv4 DNS
- `prefer_ipv4_desc` = Можеть исправить случаи, когда приложение вообще не работает. Внимание. На некоторых устройствах могут быть вылеты приложения (особенно на Android 8 и приставке Dune HD) / Could fix situations when the app isn't working at all. Note. May cause hangs and crashes (especially on Android 8 devices or Dune HD)
- `prefer_google_dns` = Предпочитать Google DNS / Prefer Google DNS
- `audio_sync_fix` = Исправление рассинхронизации звука / Audio sync fix
- `audio_sync_fix_desc` = Альтернативный способ синхронизации аудио/видео. Считается устаревшим, но, в некоторых случаях, помогает. / An alternative way to synchronize audio/video. It's considered obsolete, but in some cases, may help.
- `ambilight_ratio_fix` = Исправление Ambilight, соотношения сторон, масштаба видео и скриншотов / Ambilight/Aspect ratio/Video scale/Screenshots fix
- `ambilight_ratio_fix_desc` = Исправляет отсутствующую фоновую подсветку. Исправляет неправильное соотношение сторон или масштаб видео. Исправляет пустые скриншоты. Влияет на производительность! / Fixes absent bias lighting. Fixes incorrect aspect ratio or video scale. Fixes blank screenshots. Affects performance!
- `unlock_high_bitrate_formats` = Разблокировать 1080p vp9 форматы с высоким битрейтом / Unlock high bitrate 1080p vp9 formats
- `unlock_high_bitrate_audio_formats` = Разблокировать mp4a форматы с высоким битрейтом / Unlock high bitrate mp4a formats
- `force_legacy_codecs` = Использовать устаревшие кодеки (360p) / Force legacy codecs (360p)
- `force_legacy_codecs_desc` = Значительно повышает производительность на слабых устройствах. Максимальное разрешение 360p. / Significantly improves performance on low-end devices. Maximum resolution is 360p.
- `live_stream_fix` = Исправление прямых трансляций (1080p) / Live stream fix (1080p)
- `live_stream_fix_desc` = Внимание: перемотка трансляций будет недоступна. Значительно повышает производительность трансляций на слабых устройствах. Максимальное разрешение 1080p. / Warn, this tweak disables the rewinding of streams. Significantly improves live stream performance on low-end devices. Maximum resolution is 1080p.
- `live_stream_fix_4k` = Исправление прямых трансляций (4K) / Live stream fix (4K)
- `live_stream_fix_4k_desc` = Внимание: перемотка трансляций будет недоступна. Значительно повышает производительность трансляций. Максимальное разрешение 4K. / Warn, this tweak disables the rewinding of streams. Significantly improves live stream performance. Maximum resolution is 4K.
- `disable_stream_buffer` = Отключить буфер на стримах / Disable buffer on streams
- `disable_stream_buffer_desc` = Исправляет ситуации, когда стрим сильно отстает. Внимание: стрим может начать тормозить. / Fix for situations when the stream too far behind. Note: the stream may start to lag.
- `unlock_all_formats` = Разблокировать все видео форматы / Unlock all video formats
- `unlock_all_formats_desc` = Разблокировать форматы, которые, вероятно, не поддерживаются вашим устройством. / On some devices the firmware incorrectly reports some formats as unsupported, even if they are. (e.g. 1080p smart TVs tend to report 4k as not supported).
- `alt_presets_behavior` = Альтернативное поведение видео пресетов (ограничение пропускной способности) / Alt presets behavior (limit bandwidth)
- `alt_presets_behavior_desc` = Приложение попытается поддерживать пропускную способность близкую к пресету вместо того, чтобы выбрать точное соответсвие между разрешением, частотой кадров и кодеком. / The app will try to maintain bandwidth corresponding to selected preset instead of matching between resolution, fps and codec.
- `prefer_avc_over_vp9` = Выбор кодека: отдавать предпочтение avc над vp9 / Codec selection: prefer avc over vp9
- `prefer_avc_over_vp9_desc` = ПРЕДУПРЕЖДЕНИЕ: 1080p максимум / WARN: 1080p maximum
- `amlogic_fix` = Исправление 1080p@60fps на Amlogic / Amlogic 1080p\@60fps fix
- `amlogic_fix_desc` = Исправление потери кадров на устройствах на базе Amlogic. / Frame drop fix on Amlogic-based devices.
- `tunneled_video_playback` = Туннельное воспроизведение (Android 5+) / Tunneled video playback (Android 5+)
- `tunneled_video_playback_desc` = Внимание: могут быть проблемы с паузой! Туннельное воспроизведение обещает лучшую синхронизацию аудио/видео и более плавное воспроизведение. Требуется Андроид 5+ / NOTE: pause may not work properly! Tunneled video playback promises benefits such as better audio/video synchronization (AV sync) and smoother playback. Required Android 5+
- `disable_vsync` = Отключить вертикальную синхронизацию / Disable snap to vsync
- `disable_vsync_desc` = Этот параметр отключает выравнивание кадров по сигналу вертикальной синхронизации дисплея. Может повысить производительность на слабых устройствах за счет высвобождения ресурсов ЦП. / This option disables aligning frames with the display's vertical sync signal. This could improve performance on low-end devices by releasing CPU resources.
- `skip_codec_profile_check` = Пропустить проверку кодеков / Skip codec profile level check
- `skip_codec_profile_check_desc` = Не проверять поддержку кодеков при запуске видео. Может быть полезно для глючных прошивок. / Don't check codec support when starting a video. Could be helpful on buggy firmware.
- `force_sw_codec` = Активировать программный декодер / Force SW video decoder
- `force_sw_codec_desc` = Может воспроизводить любое видео, но производительность очень низкая. / Could play almost any video, but performance is very poor.
- `sony_frame_drop_fix` = Исправление выпадения кадров #1 / Frame drop fix #1
- `sony_frame_drop_fix_desc` = Исправляет лаги на телевизорах Сони и некоторых других устройствах. Внимание: возможны проблемы с синхронизацией аудио. / Fix lags on Sony TV and some other devices. Note: possible problems with audio synchronization.
- `amazon_frame_drop_fix` = Исправление выпадения кадров #2 / Frame drop fix #2
- `amazon_frame_drop_fix_desc` = Исправляет лаги на Amazon Stick и некоторых других устройствах. / Intended for Amazon Stick devices. May work on other devices too.
- `keep_finished_activities` = Сохранять завершённые экраны (activity) / Keep finished activities
- `disable_channels_service` = Отключить службу каналов / Disable Channels service
- `hide_settings_section` = Прятать раздел Настройки (опасно!) / Hide Settings section (dangerous!)
- `fix_empty_subs_and_channels` = Исправить пустые Подписки и Каналы / Fix empty Subscriptions and Channels
- `player_tweaks` = Для разработчиков / Developer options


# Автоматическая частота кадров  (AutoFrameRateSettingsPresenter)

```java
{
        show(() -> {});
    }
```


# Субтитры  (SubtitleSettingsPresenter)

```java
{
        AppDialogPresenter settingsPresenter = AppDialogPresenter.instance(getContext());
        settingsPresenter.appendSingleSwitch(AppDialogUtil.createSubtitleChannelOption(getContext()));
        // Can't work properly. There is no robust language detection.
        //appendSubtitleLanguageCategory(settingsPresenter);
        //appendMoreSubtitlesSwitch(settingsPresenter);
        appendSubtitleStyleCategory(settingsPresenter);
        appendSubtitleSizeCategory(settingsPresenter);
        appendSubtitlePositionCategory(settingsPresenter);
        settingsPresenter.showDialog(getContext().getString(R.string.subtitle_category_title));
    }
```

## [OFF] appendSubtitleLanguageCategory
kinds: appendRadioCategory
- `subtitle_language` = Язык субтитров / Subtitle language
- `subtitles_disabled` = Субтитры отключены / Subtitles disabled

## [OFF] appendMoreSubtitlesSwitch
kinds: appendSingleSwitch

## appendSubtitleStyleCategory
kinds: appendRadioCategory
- `subtitle_style` = Стиль субтитров / Subtitle style

## appendSubtitleSizeCategory
kinds: appendRadioCategory
- `subtitle_scale` = Масштаб субтитров / Subtitle scale

## appendSubtitlePositionCategory
kinds: appendRadioCategory
- `subtitle_position` = Нижний сдвиг субтитров / Subtitle bottom shift


# Поиск  (SearchSettingsPresenter)

```java
{
        AppDialogPresenter settingsPresenter = AppDialogPresenter.instance(getContext());
        appendSpeechRecognizerCategory(settingsPresenter);
        appendMiscCategory(settingsPresenter);
        settingsPresenter.showDialog(getContext().getString(R.string.dialog_search), () -> {
            if (mSearchData.isSearchHistoryDisabled()) {
                MediaServiceManager.instance().clearSearchHistory();
            }
        });
    }
```

## appendSpeechRecognizerCategory
kinds: appendRadioCategory
- `speech_recognizer_system` = Системный (наилучший) / System (preferred)
- `speech_recognizer_external_1` = Внешний 1 (серьезно забагован, для работы нужно отключить доступ к микрофону) / External 1 (seriously bugged, in order to work you need to disable access to the microphone)
- `speech_recognizer_external_2` = Внешний 2 (серьезно забагован) / External 2 (seriously bugged)
- `speech_engine` = Движок голосового поиска / Voice search engine

## appendMiscCategory
kinds: appendCheckedCategory
- `disable_popular_searches` = Не показывать популярные поисковые запросы / Disable popular search queries
- `typing_corrections` = Отключить автокоррекцию при наборе текста / Disable auto-correction while typing text
- `search_exit_shortcut` = Выход из поиска / Exit from the search
- `app_double_back_exit` = Двойное назад / Double back
- `disable_search_history` = Отключить историю поиска / Disable search history
- `search_background_playback` = Фоновое воспроизведение при поиске/просмотре канала / Background play while searching/browsing a channel
- `instant_voice_search` = Сразу запускать голосовой поиск / Instant voice search
- `focus_on_search_results` = Автофокусировка на результатах поиска / Autofocus on search results
- `keyboard_auto_show` = Показывать клавиатуру автоматически / Show keyboard automatically
- `keyboard_fix` = Исправить отображение клавиатуры при нажатии клавиши ОК (G20 и другие) / Prevent OK button from opening the keyboard (G20s and others)
- `player_other` = Разное / Misc


# SponsorBlock  (SponsorBlockSettingsPresenter)

```java
{
        show(null);
    }
```


# DeArrow  (DeArrowSettingsPresenter)

```java
{
        show(null);
    }
```


# Резервная копия  (BackupSettingsPresenter)

```java
{
        createAndShowDialog();
    }
```

## createAndShowDialog
kinds: 
- `app_backup_restore` = Бэкап и восстановление / Backup/Restore
- `local_backup` = Локальное резервное копирование / Local backup
- `app_backup` = Резервное копирование данных приложения / Backup app data
- `app_backup_desc` = ВНИМАНИЕ: Резервная копия будет создана в формате ZIP / NOTE: The backup will be created in zip format
- `msg_done` = Готово / Done
- `app_restore` = Восстановить данные приложения / Restore app data
- `app_restore_desc` = ВНИМАНИЕ: ZIP-бэкап нужно вручную скопировать в эту папку или через файловый менеджер, используя 'Открыть с помощью' / NOTE: The backup zip should be copied to this folder manually or in file manager, use 'Open with'
- `auto_backup_category` = Автоматическое резервное копирование / Auto backup
- `dialog_account_none` = Не выбран / None
- `once_a_day` = Один раз в день / Once a day
- `once_a_week` = Один раз в неделю / Once a week
- `once_a_month` = Один раз в месяц / Once a month
- `device_specific_backup` = Резервное копирование только для этого устройства / Backup for this device only
- `dialog_add_account` = Войти в аккаунт / Sign in
- `import_subscriptions_group` = Импортировать / Import


# UI scale  (UIScaleSettingsPresenter)

```java
{
        AppDialogPresenter settingsPresenter = AppDialogPresenter.instance(getContext());
        appendScaleUI(settingsPresenter);
        appendVideoGridScale(settingsPresenter);
        settingsPresenter.showDialog(getContext().getString(R.string.settings_ui_scale), mOnFinish);
    }
```

## appendScaleUI
kinds: appendRadioCategory
- `scale_ui` = Масштаб интерфейса / UI scale

## appendVideoGridScale
kinds: appendRadioCategory
- `video_grid_scale` = Масштаб сетки роликов / Video grid scale


# О приложении  (AboutSettingsPresenter)

```java
{
        String mainTitle = String.format("%s %s",
                getContext().getString(R.string.app_name),
                AppInfoHelpers.getAppVersionName(getContext()));
        AppDialogPresenter settingsPresenter = AppDialogPresenter.instance(getContext());
        String country = LocaleUtility.getCurrentLocale(getContext()).getCountry();
        appendUpdateCheckButton(settingsPresenter);
        appendAutoUpdateSwitch(settingsPresenter);
        appendUpdateChangelogButton(settingsPresenter);
        appendUpdateSource(settingsPresenter);
        appendInstallBridge(settingsPresenter);
        if (!Helpers.equalsAny(country, "RU", "UA")) {
            appendDonation(settingsPresenter);
            appendFeedback(settingsPresenter);
            appendLinks(settingsPresenter);
        }
        settingsPresenter.showDialog(mainTitle);
    }
```

## appendUpdateCheckButton
kinds: appendSingleButton
- `check_for_updates` = Проверить обновление / Check for updates

## appendAutoUpdateSwitch
kinds: appendRadioCategory
- `option_disabled` = Отключено / Disabled
- `sidebar_notification` = Показать уведомление на боковой панели / Show notification in sidebar
- `dialog_notification` = Уведомлять про обновление всплывающим диалогом / Notify via pop-up dialog
- `check_updates_auto` = Сообщать о наличии обновлений / Notify about updates

## appendUpdateChangelogButton
kinds: appendStringsCategory
- `update_changelog` = Изменения / Changelog

## appendUpdateSource
kinds: appendRadioCategory
- `preferred_update_source` = Выбрать источник обновлений / Select update source

## appendInstallBridge
kinds: appendSingleButton
- `install_bridge` = Установить мост ATV/Amazon / Install ATV/Amazon bridge

## appendDonation
kinds: appendStringsCategory
- `donation` = Поддержать проект / Donation

## appendFeedback
kinds: appendStringsCategory
- `feedback` = Обратная связь / Feedback

## appendLinks
kinds: appendSingleButton
- `releases` = Релизы / Releases
- `releases_url` = ?releases_url
- `sources` = Исходники / Sources
- `sources_url` = ?sources_url
- `web_site` = Веб-сайт / Web site
- `web_site_url` = ?web_site_url
