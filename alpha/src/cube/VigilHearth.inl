// All fires use the native campfire mesh. A travel stop records discovery
// independently, while a survey camp keeps its ordinary fuel state.
const bool hearth=town_depths::surveyFire(object->unused38);
const bool burning=!hearth || town_depths::fireBurning(object->unused38,object->active);
