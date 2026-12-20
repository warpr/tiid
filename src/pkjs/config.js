// The settings page, as Clay describes it:
// https://developer.repebble.com/guides/user-interfaces/app-configuration/
// Each messageKey must also be listed in package.json. PLACEHOLDER is only there
// because Clay doesn't build without any keys; the first setting can replace it.

module.exports = [
  {
    type: 'heading',
    defaultValue: 'tiid'
  },
  {
    type: 'text',
    defaultValue: 'There are no settings yet.'
  }
];
