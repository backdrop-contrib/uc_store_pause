<?php
/**
 * @file
 * Settings form for Store pause.
 */

/**
 * Form constructor for the store pause settings.
 *
 * @see uc_store_pause_settings_form_validate()
 * @see uc_store_pause_settings_form_submit()
 */
function uc_store_pause_settings_form($form, &$form_state) {
  $config = config('uc_store_pause.settings');
  $timezone = uc_store_pause_timezone();

  // Current status.
  if (uc_store_pause_is_active()) {
    $status = '<strong>' . t('The store is currently PAUSED.') . '</strong> ' . t('Customers cannot add to cart or check out.');
  }
  else {
    $status = '<strong>' . t('The store is currently OPEN.') . '</strong>';
  }
  if ($next = uc_store_pause_next_change()) {
    $args = array('@date' => format_date($next, 'custom', 'l j F Y, H:i', $timezone));
    $status .= ' ' . (uc_store_pause_is_active() ? t('It reopens on @date.', $args) : t('It closes on @date.', $args));
  }
  elseif (uc_store_pause_is_active()) {
    $status .= ' ' . t('No end time is set, so it stays paused until you change these settings.');
  }
  $phase = uc_store_pause_phase();
  $times = uc_store_pause_times();
  $now = time();
  $date_format = 'l j F Y, H:i';
  if ($phase == 'notice') {
    $status .= ' ' . t('The advance notice is showing.');
  }
  elseif ($phase == 'reopening') {
    $status .= ' ' . t('The reopening message is showing.');
  }
  elseif ($config->get('enabled')) {
    if ($phase == 'open' && $times['notice'] && $times['notice'] > $now) {
      $status .= ' ' . t('The advance notice shows from @date.', array('@date' => format_date($times['notice'], 'custom', $date_format, $timezone)));
    }
    if ($times['opening'] && $times['opening'] > $now) {
      $status .= ' ' . t('The reopening message shows from @date.', array('@date' => format_date($times['opening'], 'custom', $date_format, $timezone)));
    }
  }
  if ($config->get('repeat_yearly') && $config->get('enabled')) {
    $status .= ' ' . t('This repeats every year.');
  }
  $form['status'] = array(
    '#type' => 'markup',
    '#markup' => '<div class="messages ' . (uc_store_pause_is_active() ? 'warning' : 'status') . '">' . $status . '</div>',
  );

  $form['enabled'] = array(
    '#type' => 'checkbox',
    '#title' => t('Pause the store'),
    '#default_value' => $config->get('enabled'),
    '#description' => t('Master switch. With no start or end time, the store is paused as soon as this is saved, until it is unticked.'),
  );

  $form['window'] = array(
    '#type' => 'fieldset',
    '#title' => t('When'),
    '#description' => t('Times are in the site time zone, %timezone. Leave a start or end empty for an open-ended pause.', array('%timezone' => $timezone)),
  );
  $form['window']['repeat_yearly'] = array(
    '#type' => 'checkbox',
    '#title' => t('Repeat every year'),
    '#default_value' => $config->get('repeat_yearly'),
    '#description' => t('Enter the dates of one occurrence; they move forward a year each time it ends. For example, a pause from 1 July to 1 January the next year opens sales every January to June. Needs a start and an end, less than a year apart.'),
  );
  $cron_last = state_get('cron_last');
  $cron_status = $cron_last
    ? t('Cron last ran @ago ago.', array('@ago' => format_interval(REQUEST_TIME - $cron_last)))
    : t('Cron has not run yet.');
  $form['window']['cron_note'] = array(
    '#type' => 'item',
    '#title' => t('Timing and cron'),
    '#description' => t('Visitors who are not logged in are usually shown cached pages, which only update when the store changes phase and <a href="@cron">cron</a> runs (or a logged-in user visits). So set each time just before cron runs: if cron only runs at 7pm, a start of 6:55pm shows on the site within minutes, while 7:05pm would not show until 7pm the next day. Adding to cart and checkout are always checked at the exact time, whatever the cache shows.', array('@cron' => url('admin/config/system/cron'))) . ' ' . $cron_status,
  );
  $window = array(
    'notice_start' => array(t('Show the advance notice from'), t('Optional. The advance notice message shows from this time until the start, while the store is still open. Needs a start time.')),
    'start' => array(t('Pause from (start)'), ''),
    'opening_start' => array(t('Show the reopening message from'), t('Optional. During the pause, the reopening message replaces the banner from this time until the end. Needs an end time.')),
    'end' => array(t('Reopen at (end)'), ''),
  );
  foreach ($window as $key => $info) {
    $form['window'][$key] = array(
      '#type' => 'html_datetime',
      '#title' => $info[0],
      '#description' => $info[1],
      '#default_value' => _uc_store_pause_datetime_parts($config->get($key)),
    );
  }

  $form['messages'] = array(
    '#type' => 'fieldset',
    '#title' => t('Messages'),
  );
  $token_help = t('Tokens are supported, including %start, %end and %countdown (a live countdown to the start, or during the pause to the reopening).', array(
    '%start' => '[store-pause:start]',
    '%end' => '[store-pause:end]',
    '%countdown' => '[store-pause:countdown]',
  )) . ' ' . theme('token_tree_link');
  $form['messages']['advance_message'] = array(
    '#type' => 'text_format',
    '#title' => t('Advance notice message'),
    '#default_value' => $config->get('advance_message'),
    '#format' => $config->get('advance_format') ? $config->get('advance_format') : NULL,
    '#description' => t('Shown by the %block block from the advance notice time until the pause starts. Leave empty for no advance notice.', array('%block' => t('Store pause notice'))) . ' ' . $token_help,
  );
  $form['messages']['banner_message'] = array(
    '#type' => 'text_format',
    '#title' => t('Banner message'),
    '#default_value' => $config->get('banner_message'),
    '#format' => $config->get('banner_format') ? $config->get('banner_format') : NULL,
    '#description' => t('Shown by the %block block while the store is paused. Place the block with <a href="@layouts">Layouts</a>.', array(
      '%block' => t('Store pause notice'),
      '@layouts' => url('admin/structure/layouts'),
    )) . ' ' . $token_help,
  );
  $form['messages']['opening_message'] = array(
    '#type' => 'text_format',
    '#title' => t('Reopening message'),
    '#default_value' => $config->get('opening_message'),
    '#format' => $config->get('opening_format') ? $config->get('opening_format') : NULL,
    '#description' => t('Replaces the banner message from the reopening message time until the store reopens. Leave empty to keep the banner message until the end.') . ' ' . $token_help,
  );
  $form['messages']['cart_message'] = array(
    '#type' => 'textfield',
    '#title' => t('Cart message'),
    '#default_value' => $config->get('cart_message'),
    '#maxlength' => 512,
    '#required' => TRUE,
    '#description' => t('Plain text. Shown in place of the Add to cart button, and when someone tries to add to cart or visit the cart or checkout.'),
  );

  $form['behaviour'] = array(
    '#type' => 'fieldset',
    '#title' => t('Behaviour'),
  );
  $form['behaviour']['redirect_path'] = array(
    '#type' => 'textfield',
    '#title' => t('Redirect the cart and checkout to'),
    '#default_value' => $config->get('redirect_path'),
    '#field_prefix' => url(NULL, array('absolute' => TRUE)),
    '#description' => t('A path on this site. Use %front for the home page.', array('%front' => '<front>')),
  );
  $form['behaviour']['extra_paths'] = array(
    '#type' => 'textarea',
    '#title' => t('Also close these pages'),
    '#default_value' => $config->get('extra_paths'),
    '#rows' => 3,
    '#description' => t('Optional. Pages that redirect like the cart while the store is paused, such as a products listing. One path per line, without the leading slash; %wildcard is a wildcard, e.g. %example.', array(
      '%wildcard' => '*',
      '%example' => 'products/*',
    )),
  );
  $form['behaviour']['hide_add_to_cart'] = array(
    '#type' => 'checkbox',
    '#title' => t('Replace Add to cart and Buy it now buttons with the cart message'),
    '#default_value' => $config->get('hide_add_to_cart'),
    '#description' => t('If unticked, the buttons stay visible but adding to cart is still refused.'),
  );
  $form['behaviour']['hide_cart_block'] = array(
    '#type' => 'checkbox',
    '#title' => t('Hide the shopping cart block'),
    '#default_value' => $config->get('hide_cart_block'),
  );

  $form['actions'] = array('#type' => 'actions');
  $form['actions']['submit'] = array(
    '#type' => 'submit',
    '#value' => t('Save configuration'),
  );
  return $form;
}

/**
 * Splits a stored "Y-m-d H:i" value for an html_datetime element.
 */
function _uc_store_pause_datetime_parts($value) {
  if (empty($value) || strpos($value, ' ') === FALSE) {
    return array('date' => '', 'time' => '');
  }
  list($date, $time) = explode(' ', $value, 2);
  return array('date' => $date, 'time' => $time);
}

/**
 * Joins an html_datetime value into "Y-m-d H:i", or '' if it is empty.
 */
function _uc_store_pause_datetime_join($value) {
  if (!is_array($value) || empty($value['date'])) {
    return '';
  }
  $time = empty($value['time']) ? '00:00' : substr($value['time'], 0, 5);
  return $value['date'] . ' ' . $time;
}

/**
 * Form validation handler for uc_store_pause_settings_form().
 */
function uc_store_pause_settings_form_validate($form, &$form_state) {
  $values = $form_state['values'];

  $start = uc_store_pause_timestamp(_uc_store_pause_datetime_join($values['start']));
  $end = uc_store_pause_timestamp(_uc_store_pause_datetime_join($values['end']));
  if ($start !== NULL && $end !== NULL && $end <= $start) {
    form_set_error('end', t('The end must be after the start.'));
  }
  $notice = uc_store_pause_timestamp(_uc_store_pause_datetime_join($values['notice_start']));
  if ($notice !== NULL) {
    if ($start === NULL) {
      form_set_error('notice_start', t('The advance notice needs a start time.'));
    }
    elseif ($notice >= $start) {
      form_set_error('notice_start', t('The advance notice must start before the pause does.'));
    }
  }
  $opening = uc_store_pause_timestamp(_uc_store_pause_datetime_join($values['opening_start']));
  if ($opening !== NULL) {
    if ($end === NULL) {
      form_set_error('opening_start', t('The reopening message needs an end time.'));
    }
    elseif ($opening >= $end || ($start !== NULL && $opening <= $start)) {
      form_set_error('opening_start', t('The reopening message must start during the pause.'));
    }
  }
  if (!empty($values['repeat_yearly'])) {
    if ($start === NULL || $end === NULL) {
      form_set_error('repeat_yearly', t('A pause that repeats every year needs a start and an end.'));
    }
    elseif ($end - ($notice !== NULL ? $notice : $start) >= 365 * 86400) {
      form_set_error('repeat_yearly', t('A pause that repeats every year, including its advance notice, must be shorter than a year.'));
    }
  }

  $redirect = trim($values['redirect_path']);
  if ($redirect !== '' && $redirect !== '<front>') {
    $normal = backdrop_get_normal_path($redirect);
    // backdrop_valid_path() accepts any external URL; this must stay on site.
    if (url_is_external($normal) || !backdrop_valid_path($normal)) {
      form_set_error('redirect_path', t('The redirect path %path is not valid.', array('%path' => $redirect)));
    }
    elseif (uc_store_pause_path_is_blocked($normal)) {
      form_set_error('redirect_path', t('The redirect path cannot be the cart or checkout, which are closed while the store is paused.'));
    }
    elseif (uc_store_pause_path_matches_extra($normal, $values['extra_paths'])) {
      form_set_error('redirect_path', t('The redirect path cannot be one of the pages closed while the store is paused.'));
    }
    else {
      form_set_value($form['behaviour']['redirect_path'], $normal, $form_state);
    }
  }
}

/**
 * Form submission handler for uc_store_pause_settings_form().
 */
function uc_store_pause_settings_form_submit($form, &$form_state) {
  $values = $form_state['values'];
  $redirect = trim($values['redirect_path']);

  config('uc_store_pause.settings')
    ->set('enabled', (bool) $values['enabled'])
    ->set('repeat_yearly', (bool) $values['repeat_yearly'])
    ->set('notice_start', _uc_store_pause_datetime_join($values['notice_start']))
    ->set('start', _uc_store_pause_datetime_join($values['start']))
    ->set('opening_start', _uc_store_pause_datetime_join($values['opening_start']))
    ->set('end', _uc_store_pause_datetime_join($values['end']))
    ->set('advance_message', $values['advance_message']['value'])
    ->set('advance_format', $values['advance_message']['format'])
    ->set('banner_message', $values['banner_message']['value'])
    ->set('banner_format', $values['banner_message']['format'])
    ->set('opening_message', $values['opening_message']['value'])
    ->set('opening_format', $values['opening_message']['format'])
    ->set('cart_message', $values['cart_message'])
    ->set('redirect_path', $redirect === '' ? '<front>' : $redirect)
    ->set('extra_paths', trim($values['extra_paths']))
    ->set('hide_add_to_cart', (bool) $values['hide_add_to_cart'])
    ->set('hide_cart_block', (bool) $values['hide_cart_block'])
    ->save();

  // Cached pages may show the wrong banner or buttons for the new settings.
  state_set('uc_store_pause_phase', uc_store_pause_phase());
  cache_clear_all();

  backdrop_set_message(t('The configuration options have been saved.'));
}
