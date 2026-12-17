#include "gio/gio.h"
#include "glib-object.h"
#include "glib.h"
#include "glibconfig.h"
#include <gtk/gtk.h>
#include <stdlib.h>
#include <time.h>

#include "random.h"

#define APP_PREFIX "/com/github/rkj/canzan/"
#define KOJ_EX_NUMBER_OF_ROWS 15

static double digits = 1;
static double currentRowsSet = 2;
static int *pCurrentNumbers;
static int *pPastNumbers;
static int counter = 0;
static int shouldCleanBetweenNumbers = 0;
static int isGroupGradeSelected = 0;
static int selectedGroupGradeRow = 0;

static mt_state randomState;

static GtkLabel *pMainNumberDisplay;
static GtkLabel *pWarningLabel;

static const int groupASixthGradeGrid[10][KOJ_EX_NUMBER_OF_ROWS] = {
	{528,160,427,951,719,452,106,843,385,690,724,381,203,579,634}
	, {967,239,650,108,243,758,491,536,702,871,460,629,984,315,870}
	, {482,251,147,598,120,-643,-839,304,987,439,-671,-305,-526,760,215}
    , {106, 543, 928, 710, 954, 329, 267, 695, 514, 870, 308, 796, 632, 807, 481}
    , {815, 302, 491, 852, -169, -401, -958, 576, 740, 183, -235, -673, 340, 927, 264}
    , {360, 829, 213, 308, 497, 932, 589, 690, 147, 674, 850, 201, 765, 148, 756}
    , {769, 420, 195, -513, -854, 508, 274, 421, 963, -307, -631, -175, 286, 840, 392}
    , {241, 952, 309, 756, 487, 360, 617, 508, 873, 420, 196, 689, 204, 795, 138}
    , {654, 516, 740, 495, 536, -785, -320, -197, 201, 873, 124, -482, -968, 319, 203}
    , {185, 730, 698, 246, 809, 953, 721, 370, 617, 164, 902, 596, 480, 342, 875}
};

typedef struct {
	GtkButton *pPlayButton;
	GtkButton *pSubmitButton;
	GtkButton *pRepeatButton;
	GtkEntry * pAnswerEntry;
	GtkWindow * pMainWindow;
	GtkApplication * pApp;
} AppContextData;

typedef struct {
	int index;
	GtkButton *pRepeatButton;
	GtkButton *pSubmitButton;
	GtkEntry * pAnswerEntry;
} GroupGradeData;

typedef struct {
	int *pNumbers;
	int length;
} HistoryEntry;

static HistoryEntry *pHistory;
static int sizeOfHistory = 0;

static int getPow(double digits)
{
	int result = 1;
	for(int i = 0; i < digits; i++) {
		result *= 10;	
	}

	return result;
}

static int getRandomNumber()
{
	if(digits == 0) return 0;
	int max = getPow(digits);
	int min = getPow(digits - 1);
	uint32_t x = random_uint32(&randomState);
	do {
		x = random_uint32(&randomState);
	} while(x >= (RAND_MAX - RAND_MAX % max));
	x %= max;
	return min + (x % (max - min));
}

static void copyArray(int *pSource, int *pTarget, int size)
{
	for(int i = 0; i < size; i++) {
		pTarget[i] = pSource[i];
	}	
}

static void storeHistory(int *pCurrentNumbers, int currentRowsSet)
{
	if(pHistory == NULL) {
		pHistory = malloc(sizeof(HistoryEntry));
	}
	int *pNumbers = (int *) malloc(currentRowsSet * sizeof(int));
	copyArray(pCurrentNumbers, pNumbers, currentRowsSet);
	sizeOfHistory++;
	HistoryEntry *pTmp = realloc(pHistory, sizeOfHistory * sizeof(HistoryEntry));
	if(pTmp == NULL) {
		g_printerr("[*] ERROR: Realloc failed");
	} else {
		pHistory = pTmp;
	}
	pHistory[sizeOfHistory - 1].pNumbers = pNumbers;
	pHistory[sizeOfHistory - 1].length = currentRowsSet;
}

static gboolean handleSettingNumberLabel(gpointer user_data)
{
	AppContextData *pPointers = (AppContextData *)user_data;

	if(shouldCleanBetweenNumbers) {
		shouldCleanBetweenNumbers = 0;
		gtk_label_set_label(GTK_LABEL(pMainNumberDisplay), "");
		return TRUE;
	}

	int rowsToPlay;
	if(isGroupGradeSelected) {
		rowsToPlay = KOJ_EX_NUMBER_OF_ROWS;
	} else {
		rowsToPlay = currentRowsSet;
	}

	if(counter == rowsToPlay) {
		pPastNumbers = (int *) malloc(currentRowsSet * sizeof(int));
		copyArray(pCurrentNumbers, pPastNumbers, currentRowsSet);
		free(pCurrentNumbers);
		pCurrentNumbers = NULL;
		counter = 0;
		shouldCleanBetweenNumbers = 0;
		gtk_widget_set_sensitive(GTK_WIDGET(pPointers->pPlayButton), TRUE);
		gtk_widget_set_sensitive(GTK_WIDGET(pPointers->pRepeatButton), TRUE);
		gtk_widget_set_sensitive(GTK_WIDGET(pPointers->pSubmitButton), TRUE);
		gtk_label_set_label(GTK_LABEL(pMainNumberDisplay), "?");
		gtk_widget_grab_focus(GTK_WIDGET(pPointers->pAnswerEntry));
		return FALSE;
	}

	int randomNumber = pCurrentNumbers[counter];
	int length = snprintf(NULL, 0, "%d", randomNumber);
	char* pStringNumber = malloc(length + 1);
	snprintf(pStringNumber, length + 1, "%d", randomNumber);

	gtk_label_set_label(GTK_LABEL(pMainNumberDisplay), pStringNumber);

	free(pStringNumber);
	counter++;
	shouldCleanBetweenNumbers = 1;
	return TRUE;
}

static void handleRepeatButton(GtkButton *button, gpointer user_data)
{
	AppContextData *pPointers = (AppContextData *)user_data;
	pCurrentNumbers = pPastNumbers;
	counter = 0;
	gtk_label_set_label(GTK_LABEL(pMainNumberDisplay), "");
	gtk_widget_set_sensitive(GTK_WIDGET(pPointers->pRepeatButton), FALSE);
	gtk_widget_set_sensitive(GTK_WIDGET(pPointers->pSubmitButton), FALSE);
	gtk_editable_set_text(GTK_EDITABLE(pPointers->pAnswerEntry), "");
	//guint id = g_timeout_add(1000, handleSettingNumberLabel, user_data);
	g_timeout_add(1000, handleSettingNumberLabel, user_data);
}

static void handlePlayButton(GtkButton *button, gpointer user_data)
{
	int rowsToPlay;
	if(isGroupGradeSelected) {
		rowsToPlay = KOJ_EX_NUMBER_OF_ROWS;	
	} else {
		rowsToPlay = currentRowsSet;
	}
	pCurrentNumbers = (int *) malloc(rowsToPlay * sizeof(int));
	for(int i = 0; i < rowsToPlay; i++) {
		if(isGroupGradeSelected) {
			pCurrentNumbers[i] = groupASixthGradeGrid[selectedGroupGradeRow][i];
		} else {
			pCurrentNumbers[i] = getRandomNumber();
		}
	}

	storeHistory(pCurrentNumbers, rowsToPlay);
	
	gtk_label_set_label(GTK_LABEL(pMainNumberDisplay), "");

	AppContextData *pPointers = (AppContextData *)user_data;

	counter = 0;
	gtk_widget_set_sensitive(GTK_WIDGET(pPointers->pPlayButton), FALSE);
	gtk_widget_set_sensitive(GTK_WIDGET(pPointers->pSubmitButton), FALSE);
	gtk_editable_set_text(GTK_EDITABLE(pPointers->pAnswerEntry), "");
	//guint id = g_timeout_add(1000, handleSettingNumberLabel, user_data);
	g_timeout_add(1000, handleSettingNumberLabel, user_data);
}

static void handleSubmitButton(GtkButton *button, gpointer user_data)
{

	int result = 0;
	for(int i = 0; i < currentRowsSet; i++) {
		result += pPastNumbers[i];
	}

	AppContextData *pPointers = (AppContextData *)user_data;
	const char *pAnswer = gtk_editable_get_text(GTK_EDITABLE(pPointers->pAnswerEntry));

	char *end;
	long answer = strtol(pAnswer, &end, 10);

	if(end == pAnswer || *end != '\0') {
		g_printerr("[*] ERROR: Invalid integer on Entry");
		return;
	}

	if(result == answer) {
		gtk_label_set_label(GTK_LABEL(pMainNumberDisplay), "✔");
		gtk_widget_set_sensitive(GTK_WIDGET(pPointers->pSubmitButton), FALSE);
	} else {
		gtk_label_set_label(GTK_LABEL(pMainNumberDisplay), "X");
	}
}

static void handleDigitsSpinButton(GtkSpinButton *button, gpointer user_data)
{
	digits = gtk_spin_button_get_value_as_int(button);
}

static void handleRowsSpinButton(GtkSpinButton *button, gpointer user_data)
{
	currentRowsSet = gtk_spin_button_get_value_as_int(button);
}

static void handleSelectRowFromGroupGradeButton(GtkButton *pButton, gpointer user_data)
{
	GroupGradeData *pGroupGradeData = (GroupGradeData *)user_data;
	isGroupGradeSelected = 1;
	selectedGroupGradeRow = pGroupGradeData->index;
	gtk_widget_set_sensitive(GTK_WIDGET(pGroupGradeData->pRepeatButton), FALSE);
	gtk_widget_set_sensitive(GTK_WIDGET(pGroupGradeData->pSubmitButton), FALSE);
	gtk_editable_set_text(GTK_EDITABLE(pGroupGradeData->pAnswerEntry), "");
	gtk_label_set_label(GTK_LABEL(pMainNumberDisplay), "");
}

static void openExercisesActivated(GSimpleAction *action, GVariant *parameter, gpointer user_data)
{
	GtkBuilder *pBuild = gtk_builder_new_from_resource(APP_PREFIX"data/exercises.ui");
	GtkWidget *pExercisesWindow = GTK_WIDGET(gtk_builder_get_object(pBuild, "exercisesWindow"));

	AppContextData *pPointers = (AppContextData *)user_data;

	GtkGrid *pGrid = GTK_GRID(gtk_builder_get_object(pBuild, "exerciseGrid"));

	for(int j = 0; j < 10; j++) {

		int headerNumberLength = snprintf(NULL, 0, "%d", j + 1) + 1;
		char* pHeaderNumber = malloc(headerNumberLength + 1);
		snprintf(pHeaderNumber, headerNumberLength, "%d", j + 1);

		char* pHeaderNumberStylized = malloc(headerNumberLength + 3);
		snprintf(pHeaderNumberStylized, headerNumberLength + 3, "%s%s%s", "(", pHeaderNumber, ")");

		GtkLabel *label = GTK_LABEL(gtk_label_new(pHeaderNumberStylized));
		gtk_grid_attach(pGrid, GTK_WIDGET(label), j, 0, 1, 1);

		free(pHeaderNumber);
		free(pHeaderNumberStylized);

		for(int i = 0; i < KOJ_EX_NUMBER_OF_ROWS; i++) {

			char* pStringNumber = "";
			int length = snprintf(NULL, 0, "%d", groupASixthGradeGrid[j][i]);
			pStringNumber = malloc(length + 1);
			snprintf(pStringNumber, length + 1, "%d", groupASixthGradeGrid[j][i]);

			GtkLabel *label = GTK_LABEL(gtk_label_new(pStringNumber));

			gtk_grid_attach(pGrid, GTK_WIDGET(label), j, i + 1, 1, 1);
			free(pStringNumber);
		}
	}


	for(int i = 0; i < 10; i++) {
		GtkButton *pButton = GTK_BUTTON(gtk_button_new_with_label("Select"));
		gtk_grid_attach(pGrid, GTK_WIDGET(pButton), i, 17, 1, 1);

		GroupGradeData *pGroupData = g_new(GroupGradeData, 1);
		pGroupData->pRepeatButton = pPointers->pRepeatButton;
		pGroupData->pSubmitButton = pPointers->pSubmitButton;
		pGroupData->pAnswerEntry = pPointers->pAnswerEntry;
		pGroupData->index = i;

		g_signal_connect(pButton, "clicked", G_CALLBACK(handleSelectRowFromGroupGradeButton), pGroupData);
	}
	
	gtk_grid_set_column_spacing(pGrid, 30);

	gtk_window_set_application(GTK_WINDOW(pExercisesWindow), GTK_APPLICATION(pPointers->pApp));

	gtk_window_present(GTK_WINDOW(pExercisesWindow));
}

static void openHistoryActivated(GSimpleAction *action, GVariant *parameter, gpointer user_data)
{
	GtkBuilder *pBuild = gtk_builder_new_from_resource(APP_PREFIX"data/history.ui");
	GtkWidget *pHistoryWindow = GTK_WIDGET(gtk_builder_get_object(pBuild, "historyWindow"));

	GtkListBox *pListBox = GTK_LIST_BOX(gtk_builder_get_object(pBuild, "historyListBox"));
	gtk_widget_add_css_class(GTK_WIDGET(pListBox), "listbox");

	char* pStringNumber;
	for(int i = 0; i < sizeOfHistory; i++) {

		int totalLengthCurrentSet = 0;
		int writtenChars = 0;
		for(int j = 0; j < pHistory[i].length; j++) {

			int lengthCurrentNumber = snprintf(NULL, 0, "%d", pHistory[i].pNumbers[j]);
			totalLengthCurrentSet += lengthCurrentNumber + 1;
			if(j==0) {
				pStringNumber = malloc(lengthCurrentNumber + 1);
				writtenChars = snprintf(pStringNumber, totalLengthCurrentSet + 1, "%d", pHistory[i].pNumbers[j]);
			} else {
				pStringNumber = realloc(pStringNumber, totalLengthCurrentSet + 1);
				writtenChars += snprintf(pStringNumber + writtenChars, totalLengthCurrentSet + 1, " %d", pHistory[i].pNumbers[j]);
			}
		}
		totalLengthCurrentSet = 0;

		GtkBox *pBox = GTK_BOX(gtk_box_new(GTK_ORIENTATION_VERTICAL, 0));
		GtkLabel *pLabel = GTK_LABEL(gtk_label_new(pStringNumber));
		gtk_box_append(pBox, GTK_WIDGET(pLabel));
		gtk_list_box_append(pListBox, GTK_WIDGET(pBox));
	}
	
	free(pStringNumber);

	AppContextData *pPointers = (AppContextData *)user_data;

	gtk_window_set_application(GTK_WINDOW(pHistoryWindow), GTK_APPLICATION(pPointers->pApp));

	gtk_window_present(GTK_WINDOW(pHistoryWindow));
}

static void openSettingsActivated(GSimpleAction *action, GVariant *parameter, gpointer user_data)
{
	GtkBuilder *pBuild = gtk_builder_new_from_resource(APP_PREFIX"data/settings.ui");
	GtkSpinButton *pDigitsSpinButton = GTK_SPIN_BUTTON(gtk_builder_get_object(pBuild, "digitsSpinButton"));
	GtkSpinButton *pRowsSpinButton = GTK_SPIN_BUTTON(gtk_builder_get_object(pBuild, "rowsSpinButton"));
	GtkWidget *pSettingsWindow = GTK_WIDGET(gtk_builder_get_object(pBuild, "settingsWindow"));

	AppContextData *pPointers = (AppContextData *)user_data;

	gtk_window_set_application(GTK_WINDOW(pSettingsWindow), pPointers->pApp);

	gtk_window_present(GTK_WINDOW(pSettingsWindow));

	g_signal_connect(pDigitsSpinButton, "value-changed", G_CALLBACK(handleDigitsSpinButton), NULL);
	g_signal_connect(pRowsSpinButton, "value-changed", G_CALLBACK(handleRowsSpinButton), NULL);

	gtk_spin_button_set_value(pDigitsSpinButton, digits);
	gtk_spin_button_set_value(pRowsSpinButton, currentRowsSet);
}

static void quitActivated(GSimpleAction *action, GVariant *parameter, gpointer user_data)
{
	free(pPastNumbers);
	free(pCurrentNumbers);
	for(int i = 0; i < sizeOfHistory; i++) {
		free(pHistory[i].pNumbers);
	}
	free(pHistory);
	GApplication *pApp = G_APPLICATION(user_data);
	g_application_quit(pApp);
}

static gboolean closeWindow(GtkWindow *window, gpointer user_data)
{
	g_application_quit(G_APPLICATION(user_data));
	return TRUE;
}

static AppContextData* connectMainWindowSignals(GtkBuilder *build)
{
	GtkButton *pPlayButton;
	GtkButton *pRepeatButton;
	GtkButton *pSubmitButton;
	GtkEntry *pAnswerEntry;
	GtkBox *pWarningBar;

	pPlayButton = GTK_BUTTON(gtk_builder_get_object(build, "playButton"));
	pRepeatButton = GTK_BUTTON(gtk_builder_get_object(build, "repeatButton"));
	pSubmitButton = GTK_BUTTON(gtk_builder_get_object(build, "submitButton"));
	pAnswerEntry = GTK_ENTRY(gtk_builder_get_object(build, "answerEntry"));
	pMainNumberDisplay = GTK_LABEL(gtk_builder_get_object(build, "mainDisplayNumbers"));
	pWarningBar = GTK_BOX(gtk_builder_get_object(build, "warningBar"));
	pWarningLabel = GTK_LABEL(gtk_builder_get_object(build, "warningLabel"));

	if(pPlayButton == NULL) {
		g_printerr("[*] ERROR: Could not find play button object inside canzan.ui");
	}
	
	if(pRepeatButton == NULL) {
		g_printerr("[*] ERROR: Could not find repeat button object inside canzan.ui");
	}

	if(pSubmitButton == NULL) {
		g_printerr("[*] ERROR: Could not find submit button object inside canzan.ui");
	}

	if(pAnswerEntry == NULL) {
		g_printerr("[*] ERROR: Could not find entry object inside canzan.ui");
	}

	if(pMainNumberDisplay == NULL) {
		g_printerr("[*] ERROR: Could not find main number display object inside canzan.ui");
	}

	gtk_widget_add_css_class(GTK_WIDGET(pMainNumberDisplay), "mainLabel");
	gtk_widget_add_css_class(GTK_WIDGET(pWarningBar), "warningBar");

	AppContextData *pPointers = g_new(AppContextData, 1);
	pPointers->pPlayButton = pPlayButton;
	pPointers->pRepeatButton = pRepeatButton;
	pPointers->pSubmitButton = pSubmitButton;
	pPointers->pAnswerEntry = pAnswerEntry;

	gtk_widget_set_can_focus(GTK_WIDGET(pAnswerEntry), TRUE);

	g_signal_connect(pPlayButton, "clicked", G_CALLBACK(handlePlayButton), pPointers);
	g_signal_connect(pRepeatButton, "clicked", G_CALLBACK(handleRepeatButton), pPointers);
	g_signal_connect(pSubmitButton, "clicked", G_CALLBACK(handleSubmitButton), pPointers);
	g_signal_connect(pAnswerEntry, "activate", G_CALLBACK(handleSubmitButton), pPointers);

	gtk_widget_set_sensitive(GTK_WIDGET(pRepeatButton), FALSE);
	gtk_widget_set_sensitive(GTK_WIDGET(pSubmitButton), FALSE);

	pCurrentNumbers = (int *) malloc(currentRowsSet * sizeof(int));

	return pPointers;
}

static void createActions(AppContextData *pPointers)
{
	const GActionEntry window_entries[] = {
		{ "openHistory", openHistoryActivated, NULL, NULL, NULL, {0,0,0}}	
		, { "openSettings", openSettingsActivated, NULL, NULL, NULL, {0,0,0}}
		, { "openExercises", openExercisesActivated, NULL, NULL, NULL, {0,0,0}}
	};

	g_action_map_add_action_entries(G_ACTION_MAP(pPointers->pMainWindow), window_entries, G_N_ELEMENTS(window_entries), pPointers);
}

static void createAppActions(GtkApplication *app)
{
	const GActionEntry window_entries[] = {
		{ "quit", quitActivated, NULL, NULL, NULL, {0,0,0}}	
	};

	g_action_map_add_action_entries(G_ACTION_MAP(app), window_entries, G_N_ELEMENTS(window_entries), app);
}
static void cssParsingError(GtkCssProvider *provider, GtkCssSection *section, GError *error, gpointer user_data)
{
    g_printerr("CSS parsing error: %s\n", error->message);
}

static void provideCss()
{

	GdkDisplay *pDisplay = gdk_display_get_default();
	GtkCssProvider *pProvider = gtk_css_provider_new();

	g_signal_connect(pProvider, "parsing-error", G_CALLBACK(cssParsingError), NULL);

	gtk_css_provider_load_from_resource(pProvider, APP_PREFIX"data/styles.css");
	gtk_style_context_add_provider_for_display(pDisplay, GTK_STYLE_PROVIDER(pProvider), GTK_STYLE_PROVIDER_PRIORITY_APPLICATION);
	g_object_unref(pProvider);
}

static void activate(GtkApplication *app, gpointer user_data)
{
	GtkBuilder *pBuild;
	GtkBuilder *pMenuBuild;
	GtkWidget *pMainWindow;
	GMenuModel *pMenu;
	GtkWidget *pMenuBar;

	pBuild = gtk_builder_new_from_resource(APP_PREFIX"data/canzan.ui");
	pMainWindow = GTK_WIDGET(gtk_builder_get_object(pBuild, "window"));

	g_signal_connect(pMainWindow, "close-request", G_CALLBACK(closeWindow), app);
	gtk_window_set_application(GTK_WINDOW(pMainWindow), GTK_APPLICATION(app));

	pMenuBuild = gtk_builder_new_from_resource(APP_PREFIX"data/menu.ui");

	pMenu = G_MENU_MODEL(gtk_builder_get_object(pMenuBuild, "menu"));
	pMenuBar = GTK_WIDGET(gtk_builder_get_object(pBuild, "menuBar"));

	if(pMenu != NULL && pMenuBar != NULL) {
		gtk_popover_menu_bar_set_menu_model(GTK_POPOVER_MENU_BAR(pMenuBar), pMenu);
	} else {
		g_printerr("[*] ERROR: Could not find menu object inside menu.ui");
	}

	AppContextData* pPointers = connectMainWindowSignals(pBuild);

	pPointers->pApp = app;
	pPointers->pMainWindow = GTK_WINDOW(pMainWindow);
	
	createActions(pPointers);

	provideCss();

	gtk_window_present(GTK_WINDOW(pMainWindow));

	g_object_unref(pMenuBuild);
	g_object_unref(pBuild);

	initialize_state(&randomState, (uint32_t) time(NULL));
}

static void startup(GtkApplication *app, gpointer user_data)
{
	createAppActions(app);
}

int main(int argc, char **argv)
{
	GtkApplication *pApp;
	int status;

	pApp = gtk_application_new("org.rkj.anzan", G_APPLICATION_DEFAULT_FLAGS);
	g_signal_connect(pApp, "startup", G_CALLBACK(startup), NULL);
	g_signal_connect(pApp, "activate", G_CALLBACK(activate), NULL);

	status = g_application_run(G_APPLICATION(pApp), argc, argv);

	g_object_unref(pApp);

	return status;
}
