#include "utils.h"
#include <stdlib.h>
#include <string.h>

#define BUFFER_SIZE 4096

void
load_default_scripts(){

    gchar *scripts_dir = get_scripts_dir_path();
    gchar *script_opts_dir = get_script_opts_dir_path();
    gchar *script_font_dir = get_script_fonts_dir_path();
    gchar *user_data_dir = g_strconcat(g_get_user_data_dir(), "/ecotube", NULL);


    // remove modernx script
    gchar *modernx_path = g_build_filename(scripts_dir, "modernx.lua", NULL );
    if(access(modernx_path, F_OK) == 0){
        GError *error = NULL;
        GFile *modernx_file = g_file_new_for_path(modernx_path);
        if(!g_file_delete(modernx_file, NULL, &error)){
            if (error) {
                g_warning("Failed to delete file: %s\n", error->message);
                g_error_free(error);
            } else {
                g_warning("Unknown error occurred while deleting file.\n");
            }
        }else{
            g_warning("File deleted successfully.\n");
        }
        g_object_unref(modernx_file);
    }

    struct {
        char *script;
        char *script_path;
    } scripts [] = {
        {"modernz.lua", scripts_dir},
        {"thumbfast.lua", scripts_dir},
        {"modernz.conf", script_opts_dir},
        {"fluent-system-icons.ttf", script_font_dir},
        {"material-design-icons.ttf", script_font_dir},
        {"mpv-reload.lua", scripts_dir},
        {"hq.conf", user_data_dir},
        {"vhq.conf", user_data_dir},
        {"powersave.conf", user_data_dir},
        {NULL, NULL}
    };

    gchar *src_path = NULL;
    gchar *dest_path = NULL;
    GError *error = NULL;

    
    for(size_t x=0; x<G_N_ELEMENTS(scripts); x++){
        gchar *script = scripts[x].script;
        if(!script){
            continue;
        }
        gchar *script_path = scripts[x].script_path;

        gchar *subdir = g_strconcat("ecotube", "/", script, NULL);

        src_path  = g_build_filename(DATADIR, subdir, NULL );
        dest_path = g_build_filename(script_path, script, NULL );
        g_free(subdir);

        if (access(src_path, F_OK) == 0) {
            GFile *src_file  = g_file_new_for_path(src_path);
            GFile *dest_file = g_file_new_for_path(dest_path);
            g_file_copy(g_file_new_for_path(src_path), g_file_new_for_path(dest_path), G_FILE_COPY_OVERWRITE, NULL, NULL, NULL, &error );
            if(error){
                g_warning(  "Failed to copy file from '%s' to '%s'. "
                        "Reason: %s",
                        src_path,
                        dest_path,
                        error->message );   
                g_error_free(error);
                error = NULL;   
            }
            g_object_unref(src_file);
            g_object_unref(dest_file);

        }
    }
    g_free(src_path);
    g_free(dest_path);
    g_free(script_opts_dir);
    g_free(script_font_dir);

}

gboolean load_shaders(char *folder_name) {

    GError *error = NULL;

    gchar *user_data_dir = g_strconcat(g_get_user_data_dir(), "/ecotube", NULL);
    gchar *subdir = g_strconcat("ecotube", "/", folder_name, NULL);
    gchar *src_path  = g_build_filename(DATADIR, subdir, NULL );
    gchar *dest_path = g_build_filename(user_data_dir, folder_name, NULL );

    GFile *source  = g_file_new_for_path(src_path);
    GFile *destination  = g_file_new_for_path(dest_path);

    GError *local_error = NULL;
    if (!g_file_make_directory_with_parents(destination, NULL, &local_error)) {
        if (!g_error_matches(local_error, G_IO_ERROR, G_IO_ERROR_EXISTS)) {
            //g_propagate_error(error, local_error);
            g_error("Failed to access files:%s", error->message);
            return FALSE;
        }
        g_clear_error(&local_error);
    }

    GFileEnumerator *enumerator = g_file_enumerate_children(
        source,
        G_FILE_ATTRIBUTE_STANDARD_NAME "," G_FILE_ATTRIBUTE_STANDARD_TYPE,
        G_FILE_QUERY_INFO_NOFOLLOW_SYMLINKS,
        NULL,
        &error
    );
    if (!enumerator) return FALSE;

    GFileInfo *info = NULL;
    gboolean success = TRUE;

    while ((info = g_file_enumerator_next_file(enumerator, NULL, &error)) != NULL) {
        const char *name = g_file_info_get_name(info);
        GFileType type = g_file_info_get_file_type(info);

        GFile *child_src = g_file_get_child(source, name);
        GFile *child_dst = g_file_get_child(destination, name);

        if (type == G_FILE_TYPE_DIRECTORY) {
            continue;
        } else {
            // Copy individual files
            success = g_file_copy(
                child_src,
                child_dst,
                G_FILE_COPY_OVERWRITE | G_FILE_COPY_NOFOLLOW_SYMLINKS,
                NULL, NULL, NULL,
                &error
            );
            if(error){
                g_warning(  "Failed to copy file from '%s' to '%s'. "
                        "Reason: %s",
                        name,
                        user_data_dir,
                        error->message );   
                g_error_free(error);
                error = NULL;   
            }
        }

        g_object_unref(child_src);
        g_object_unref(child_dst);
        g_object_unref(info);

        if (!success) break;
    }

    g_object_unref(enumerator);
    return success;
}


gboolean
is_modern_osd(){
    gchar *modernx_osd = "modernz.lua";
    gchar *scripts_dir = get_scripts_dir_path();

    gchar *script_path = g_build_filename(scripts_dir, modernx_osd, NULL );
    if (access(script_path, F_OK) == 0) {
        return TRUE;
    }

    return FALSE;
}

gboolean 
is_plugged(void){
    FILE *file = fopen("/sys/class/power_supply/AC/online", "r");
    if (!file) {
        g_debug("Unable to check power status");
        return FALSE;
    }
    int status;
    if (fscanf(file, "%d", &status) == 1) {
        if (status == 1) {
            g_debug("Laptop is plugged in.\n");
            return TRUE;
        } else if (status == 0) {
            g_debug("Laptop is on battery.\n");
            return FALSE;
        } else {
            g_debug("Unknown power status: %d\n", status);
            return FALSE;
        }
    } else {
        g_debug("Failed to read power status.\n");
        return FALSE;
    }

    fclose(file);
}


gboolean
is_laptop(void){
    FILE *file = fopen("/sys/class/dmi/id/chassis_type", "r");
    if (!file) {
        file = fopen("/sys/devices/virtual/dmi/id/chassis_type", "r");
        if (!file) return FALSE; 
    }
    
    char type[16];
    if (fgets(type, sizeof(type), file)) {
        int chassis_type = atoi(type);
        fclose(file);
        
        if (chassis_type >= 8 && chassis_type <= 15 && chassis_type != 13) {
            return TRUE;
        }
        return 0;
    }
    
    fclose(file);
    return FALSE;
}

void
display_pdf (GtkApplication *app, gpointer user_data){


    GtkWidget *window = gtk_application_window_new (app);
    gtk_window_set_title (GTK_WINDOW (window), "PDF Viewer");
    gtk_window_set_default_size (GTK_WINDOW (window), 800, 600);

    GtkWidget *web_view = webkit_web_view_new ();

    gtk_window_set_child (GTK_WINDOW (window), web_view);

    char *pdf_path = (char *) user_data;
    webkit_web_view_load_uri (WEBKIT_WEB_VIEW (web_view), pdf_path);

    gtk_window_present (GTK_WINDOW (window));

}

void replace_in_line(char *line, const char *old_str, const char *new_str, FILE *out) {
    char *pos = line;
    char *found;
    size_t old_len = strlen(old_str);

    while ((found = strstr(pos, old_str)) != NULL) {
        // Write everything before the match
        fwrite(pos, 1, found - pos, out);
        // Write the replacement string
        fputs(new_str, out);
        // Advance pointer past the old substring
        pos = found + old_len;
    }
    // Write the remainder of the line
    fputs(pos, out);
}

int find_and_replace_file(const char *filename, const char *old_str, const char *new_str) {
    if (strlen(old_str) == 0) return -1;

    gchar *user_data_dir = g_strconcat(g_get_user_data_dir(), "/ecotube", NULL);

    FILE *in = fopen(filename, "rb");
    if (!in) {
        perror("Error opening input file");
        return -1;
    }

    const char *temp_name = g_strconcat(user_data_dir, "/temp_replace.tmp", NULL);
    FILE *out = fopen(temp_name, "wb");
    if (!out) {
        perror("Error creating temporary file");
        fclose(in);
        return -1;
    }

    char buffer[BUFFER_SIZE];
    while (fgets(buffer, sizeof(buffer), in) != NULL) {
        replace_in_line(buffer, old_str, new_str, out);
    }

    fclose(in);
    fclose(out);

    if (remove(filename) != 0) {
        perror("Error deleting original file");
        return -1;
    }
    if (rename(temp_name, filename) != 0) {
        perror("Error renaming temporary file");
        return -1;
    }

    return 0;
}