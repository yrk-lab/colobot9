# The C++ files of CBot, its tests and the game, for the edg9 build
# (mkfile, game.mk) and clang's (native/clang.mk).

# CBot/src/CMakeLists.txt
CBOT=CBotCStack CBotClass CBotDebug CBotDefParam CBotExternalCall \
	CBotFileUtils CBotInstr/CBotBlock CBotInstr/CBotBoolExpr \
	CBotInstr/CBotBreak CBotInstr/CBotCase CBotInstr/CBotCatch \
	CBotInstr/CBotCondition CBotInstr/CBotDefArray \
	CBotInstr/CBotDefBoolean CBotInstr/CBotDefClass \
	CBotInstr/CBotDefFloat CBotInstr/CBotDefInt CBotInstr/CBotDefString \
	CBotInstr/CBotDo CBotInstr/CBotEmpty CBotInstr/CBotExprLitBool \
	CBotInstr/CBotExprLitChar CBotInstr/CBotExprLitNan \
	CBotInstr/CBotExprLitNull CBotInstr/CBotExprLitNum \
	CBotInstr/CBotExprLitString CBotInstr/CBotExprRetVar \
	CBotInstr/CBotExprUnaire CBotInstr/CBotExprVar \
	CBotInstr/CBotExpression CBotInstr/CBotFieldExpr CBotInstr/CBotFor \
	CBotInstr/CBotFunction CBotInstr/CBotIf CBotInstr/CBotIndexExpr \
	CBotInstr/CBotInstr CBotInstr/CBotInstrCall \
	CBotInstr/CBotInstrMethode CBotInstr/CBotInstrUtils \
	CBotInstr/CBotLeftExpr CBotInstr/CBotLeftExprVar \
	CBotInstr/CBotListArray CBotInstr/CBotListExpression \
	CBotInstr/CBotListInstr CBotInstr/CBotLogicExpr CBotInstr/CBotNew \
	CBotInstr/CBotParExpr CBotInstr/CBotPostIncExpr \
	CBotInstr/CBotPreIncExpr CBotInstr/CBotRepeat CBotInstr/CBotReturn \
	CBotInstr/CBotSwitch CBotInstr/CBotThrow CBotInstr/CBotTry \
	CBotInstr/CBotTwoOpExpr CBotInstr/CBotWhile CBotProgram CBotStack \
	CBotToken CBotTypResult CBotUtils CBotVar/CBotVar \
	CBotVar/CBotVarArray CBotVar/CBotVarBoolean CBotVar/CBotVarClass \
	CBotVar/CBotVarFloat CBotVar/CBotVarInt CBotVar/CBotVarPointer \
	CBotVar/CBotVarString stdlib/Compilation stdlib/FileFunctions \
	stdlib/MathFunctions stdlib/StringFunctions
COMMON=stringutils stringutils_case
TESTS=CBot_test CBotToken_test CBotFileUtils_test

# The game: colobot-base/src as the minigl build has it
# (cmake -DCOLOBOT_GRAPHICS=minigl), without what Plan 9's versions replace
GAME=app/app app/controller app/input app/modman app/pathman \
	app/pausemanager common/config_file common/event common/font_loader \
	common/image common/image_png_sdl common/key common/language \
	common/logger common/profiler \
	common/regex_utils common/resources/inputstream \
	common/resources/inputstreambuffer common/resources/outputstream \
	common/resources/outputstreambuffer common/resources/physfs_utils \
	common/resources/resourcemanager common/resources/sdl_file_wrapper \
	common/resources/sdl_memory_wrapper common/resources/sndfile_wrapper \
	common/restext common/settings common/system/system \
	common/system/system_plan9 graphics/core/color \
	graphics/core/framebuffer graphics/core/type graphics/engine/camera \
	graphics/engine/cloud graphics/engine/engine graphics/engine/lightman \
	graphics/engine/lightning graphics/engine/oldmodelmanager \
	graphics/engine/particle graphics/engine/planet graphics/engine/pyro \
	graphics/engine/pyro_manager graphics/engine/terrain \
	graphics/engine/text graphics/engine/water graphics/minigl/mg_device \
	graphics/minigl/mg_renderers graphics/model/model \
	graphics/model/model_gltf graphics/model/model_input \
	graphics/model/model_manager graphics/model/model_mesh \
	graphics/model/model_mod graphics/model/model_output \
	graphics/model/model_txt level/level_category level/mainmovie \
	level/parser/parser level/parser/parserexceptions \
	level/parser/parserline level/parser/parserparam level/player_profile \
	level/robotmain level/scene_conditions level/scoreboard math/half \
	object/auto/auto object/auto/autobase object/auto/autoconvert \
	object/auto/autoderrick object/auto/autodestroyer object/auto/autoegg \
	object/auto/autofactory object/auto/autoflag object/auto/autohouston \
	object/auto/autojostle object/auto/autokid object/auto/autolabo \
	object/auto/automush object/auto/autonest \
	object/auto/autonuclearplant object/auto/autoportico \
	object/auto/autopowercaptor object/auto/autopowerplant \
	object/auto/autopowerstation object/auto/autoradar \
	object/auto/autorepair object/auto/autoresearch object/auto/autoroot \
	object/auto/autotower object/auto/autovault object/drive_type \
	object/implementation/power_container_impl \
	object/implementation/program_storage_impl \
	object/implementation/programmable_impl \
	object/implementation/task_executor_impl \
	object/interface/trace_drawing_object object/motion/motion \
	object/motion/motionant object/motion/motionbee \
	object/motion/motionhuman object/motion/motionlevelcontroller \
	object/motion/motionqueen object/motion/motionspider \
	object/motion/motiontoto object/motion/motionvehicle \
	object/motion/motionworm object/object object/object_factory \
	object/object_manager object/object_type object/old_object \
	object/old_object_interface object/subclass/base_alien \
	object/subclass/base_building object/subclass/base_robot \
	object/subclass/base_vehicle object/subclass/exchange_post \
	object/subclass/shielder object/subclass/static_object \
	object/task/task object/task/taskadvance object/task/taskbuild \
	object/task/taskdeletemark object/task/taskfire \
	object/task/taskfireant object/task/taskflag object/task/taskgoto \
	object/task/taskgungoal object/task/taskinfo object/task/taskmanip \
	object/task/taskpen object/task/taskrecover object/task/tasksearch \
	object/task/taskshield object/task/taskspiderexplo \
	object/task/tasktake object/task/taskterraform object/task/taskturn \
	object/task/taskwait object/tool_type physics/physics \
	script/cbottoken script/script script/scriptfunc \
	sound/oalsound/alsound sound/oalsound/buffer sound/oalsound/channel \
	sound/oalsound/check sound/sound sound/sound_type ui/controls/button \
	ui/controls/check ui/controls/color ui/controls/control \
	ui/controls/edit ui/controls/editvalue ui/controls/enumslider \
	ui/controls/gauge ui/controls/group ui/controls/image \
	ui/controls/interface ui/controls/key ui/controls/label \
	ui/controls/list ui/controls/map ui/controls/scroll \
	ui/controls/shortcut ui/controls/slider ui/controls/target \
	ui/controls/window ui/debug_menu ui/displayinfo ui/displaytext \
	ui/filedialog ui/maindialog ui/mainmap ui/mainshort ui/mainui \
	ui/object_interface ui/particles_generator ui/screen/screen \
	ui/screen/screen_appearance ui/screen/screen_io \
	ui/screen/screen_io_read ui/screen/screen_io_write \
	ui/screen/screen_level_list ui/screen/screen_loading \
	ui/screen/screen_main_menu ui/screen/screen_mod_list \
	ui/screen/screen_player_select ui/screen/screen_quit \
	ui/screen/screen_setup ui/screen/screen_setup_controls \
	ui/screen/screen_setup_display ui/screen/screen_setup_game \
	ui/screen/screen_setup_graphics ui/screen/screen_setup_sound \
	ui/screen/screen_welcome ui/studio

# Plan 9 versions of POSIX calls the game makes, and what edg9's runtime
# lacks (the edg9 build)
GLUE=getopt posix exceptptr
