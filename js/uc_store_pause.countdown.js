/**
 * @file
 * Live countdown for the [store-pause:countdown] token.
 *
 * The target time is in the markup, so the countdown is right even on a page
 * served from the page cache.
 */
(function ($) {

  'use strict';

  /**
   * Formats a number of seconds as "2 days 4 hours 12 minutes 5 seconds",
   * leaving out leading units that are zero.
   */
  function formatRemaining(seconds) {
    var units = [
      [86400, '1 day', '@count days'],
      [3600, '1 hour', '@count hours'],
      [60, '1 minute', '@count minutes'],
      [1, '1 second', '@count seconds']
    ];
    var parts = [];
    for (var i = 0; i < units.length; i++) {
      var count = Math.floor(seconds / units[i][0]);
      seconds -= count * units[i][0];
      if (count > 0 || parts.length || i === units.length - 1) {
        parts.push(Backdrop.formatPlural(count, units[i][1], units[i][2]));
      }
    }
    return parts.join(' ');
  }

  Backdrop.behaviors.ucStorePauseCountdown = {
    attach: function (context) {
      $(context).find('.uc-store-pause-countdown').once('uc-store-pause-countdown').each(function () {
        var $element = $(this);
        var target = parseInt($element.attr('data-uc-store-pause-target'), 10) * 1000;
        if (!target) {
          return;
        }
        var timer;
        var tick = function () {
          var remaining = Math.max(0, Math.floor((target - Date.now()) / 1000));
          $element.text(formatRemaining(remaining));
          if (remaining === 0) {
            $element.addClass('uc-store-pause-countdown--finished');
            window.clearInterval(timer);
          }
        };
        tick();
        timer = window.setInterval(tick, 1000);
      });
    }
  };

})(jQuery);
