#include "my_tree.h"
#include <assert.h>
#include "my_log.h"
#include <string.h>
#include <stdarg.h>
#include <set>
#include <dump_colors.h>

static err_code_t tree_dot          (char* filename, my_tree_t* tree, node_t* curr_node, const char* curr_action, va_list args);
static err_code_t make_tree_node    (FILE* dot_file, my_tree_t* tree, node_t* curr_node, const char* curr_action, va_list args);
static int        make_node         (FILE* dot_file, my_tree_t* tree, node_t* curr_node, node_t* node_to_select, const char* curr_action, size_t recurs_level, size_t max_recurs, std::set<node_t*>& visited);
static size_t     generate_dot_file (my_tree_t* tree, node_t* curr_node, const char* curr_action, va_list args);
static err_code_t generate_root_info(FILE* dot_file, my_tree_t* tree);
static err_code_t init_graph        (FILE* dot_file);

#define DOT_(...) fprintf(dot_file, __VA_ARGS__);

err_code_t tree_dump(my_tree_t* tree, node_t* curr_node DEBUG_INFO, const char* curr_action, ...)
{
    assert(tree);
    assert(funcname);
    assert(filename);

    va_list args;
    va_start(args, curr_action);

    LOG("<pre>\nTree dump called from %s() in %s:%d for tree %p\n\n", funcname, filename, fileline, tree);
#ifndef NDEBUG
    LOG("Rootname = %s at [%p] created in %s() %s:%d\n\n", tree->rootname, tree, tree->funcname, tree->filename, tree->codeline);
#endif

    size_t tree_num = generate_dot_file(tree, curr_node, curr_action, args) - 1;
    LOG("<img src=img/%zd.png>\n", tree_num);
    LOG("End printing tree -----------------------------------------------------\n</pre>");

    va_end(args);

    return OK;
}

size_t generate_dot_file(my_tree_t* tree, node_t* curr_node, const char* curr_action, va_list args)
{
    assert(tree != NULL);

    static size_t graphs_counter = 0;
    const char* txt_filename = "tree_dump/dot/%lu.dot";
    const char* base_command = "dot tree_dump/dot/%lu.dot -o tree_dump/img/%lu.png -Tpng";

    char* implementation    = (char*)calloc(strlen(base_command) + 20, sizeof(char));
    char* txt_full_filename = (char*)calloc(strlen(txt_filename)  + 20, sizeof(char));

    sprintf(implementation, base_command, graphs_counter, graphs_counter);
    sprintf(txt_full_filename, txt_filename, graphs_counter);

    tree_dot(txt_full_filename, tree, curr_node, curr_action, args);
    system(implementation);

    free(implementation);
    free(txt_full_filename);

    graphs_counter++;

    return graphs_counter;
}

err_code_t tree_dot(char* filename, my_tree_t* tree, node_t* curr_node, const char* curr_action, va_list args)
{
    assert(filename != NULL);
    FILE* SAFE_OPEN_FILE(dot_file, filename, "w");

    init_graph(dot_file);

    generate_root_info(dot_file, tree);
    make_tree_node(dot_file, tree, curr_node, curr_action, args);

    DOT_("}\n");

    fclose(dot_file);

    return OK;
}

static err_code_t init_graph(FILE* dot_file)
{
    DOT_("digraph{\nrankdir = TB;\nbgcolor=" BACKGROUND_COLOR ";");

    return OK;
}

err_code_t generate_root_info(FILE* dot_file, my_tree_t* tree)
{
    DOT_("root[shape = Mrecord; label = \"{Tree at %p|Tree size = %zd|<r1> Root at %p}\" color = " ROOT_SHAPE_COLOR "]\n", tree, tree->size, tree->root);
    DOT_("root->tree%p [color = " ROOT_INFO_EDGE_COLOR "];\n", tree->root);

    return OK;
}

err_code_t make_tree_node(FILE* dot_file, my_tree_t* tree, node_t* curr_node, const char* curr_action, va_list args)
{
    assert(tree);
    char* formatted_action = (char*)calloc(strlen(curr_action) + 100, sizeof(char));
    vsprintf(formatted_action, curr_action, args);

    std::set<node_t*> visited;
    for (size_t i = 0; i < tree->all_nodes.size(); i++)
        make_node(dot_file, tree, tree->all_nodes[i], curr_node, formatted_action, 0, tree->size, visited);

    free(formatted_action);

    return OK;
}

static int make_node(FILE* dot_file, my_tree_t* tree, node_t* curr_node, node_t* node_to_select, const char* curr_action, size_t recurs_level, size_t max_recurs, std::set<node_t*>& visited)
{
    assert(dot_file);
    assert(curr_action);
    assert(tree);

    if (recurs_level > max_recurs) return ERROR_TREE_LOOPED;
    if (visited.find(curr_node) != visited.end()) return OK;
    visited.insert(curr_node);

    const char* fill_color  = curr_node->successors.empty() ? ENDING_LEAVES_TREE : DEFAULT_SHAPE_COLOR;
    const char* shape_color = "";

    if (curr_node == node_to_select)
    {
        shape_color = ", color = \"" CURRENT_NODE_SHAPE_COLOR "\"; penwidth=3;";
        DOT_("info_node[shape = Mrecord, style = \"filled\", fillcolor = " CURRENT_NODE_COLOR ", label = \"");
        DOT_("%s", curr_action);
        DOT_("\", constraint = false];\n");
        DOT_("info_node->tree%p;\n", curr_node);
    }

    DOT_("tree%p[shape = record; label = \"{addr = %p | data = %d}\"; style=\"filled\", fillcolor = \"%s\" %s];\n",
         curr_node, curr_node, curr_node->data, fill_color, shape_color);

    for (size_t i = 0; i < curr_node->successors.size(); i++)
    {
        node_t* succ = tree->id_to_node[curr_node->successors[i]];
        DOT_("tree%p->tree%p [color = %s];\n", curr_node, succ, DEFAULT_EDGE_COLOR);
        make_node(dot_file, tree, succ, node_to_select, curr_action, recurs_level + 1, max_recurs, visited);
    }

    return OK;
}

err_code_t dump_graph_to_dot(my_tree_t* graph, const char* filename, const char* title)
{
    assert(graph);
    assert(filename);

    FILE* dot_file = fopen(filename, "w");
    if (!dot_file)
    {
        printf("[ERROR] Не удалось создать файл дампа: %s\n", filename);
        return ERROR_FILE;
    }

    DOT_("digraph {\nrankdir = TB;\nbgcolor=\"" BACKGROUND_COLOR "\";\n");
    DOT_("labelloc=\"t\";\nlabel=\"%s\";\n", title ? title : "Graph");

    // узлы
    for (size_t i = 0; i < graph->all_nodes.size(); i++)
    {
        node_t* n = graph->all_nodes[i];
        const char* shape = "record";
        const char* fill  = DEFAULT_SHAPE_COLOR;
        
        if (n->data == NODE_START) { shape = "oval";          fill = "lightblue";  }
        if (n->data == NODE_END)   { shape = "doubleoctagon"; fill = "lightcoral"; }
        
        // Генерируем ID и label напрямую, без статических буферов
        char node_id[32], node_label[64];
        if (n->data == NODE_START) {
            snprintf(node_id, sizeof(node_id), "START");
            snprintf(node_label, sizeof(node_label), "START");
        } else if (n->data == NODE_END) {
            snprintf(node_id, sizeof(node_id), "END");
            snprintf(node_label, sizeof(node_label), "END");
        } else {
            snprintf(node_id, sizeof(node_id), "N%d", n->data);
            snprintf(node_label, sizeof(node_label), "Node %d", n->data);
        }
        
        DOT_("%s [shape=%s, style=filled, fillcolor=\"%s\", label=\"%s\"];\n",
             node_id, shape, fill, node_label);
    }

    // ребра
    for (size_t i = 0; i < graph->all_nodes.size(); i++)
    {
        node_t* n = graph->all_nodes[i];
        
        char from_id[32];
        if (n->data == NODE_START) snprintf(from_id, sizeof(from_id), "START");
        else if (n->data == NODE_END) snprintf(from_id, sizeof(from_id), "END");
        else snprintf(from_id, sizeof(from_id), "N%d", n->data);
        
        for (size_t j = 0; j < n->successors.size(); j++)
        {
            char to_id[32];
            int succ = n->successors[j];
            if (succ == NODE_START) snprintf(to_id, sizeof(to_id), "START");
            else if (succ == NODE_END) snprintf(to_id, sizeof(to_id), "END");
            else snprintf(to_id, sizeof(to_id), "N%d", succ);
            
            DOT_("%s -> %s [color=\"" DEFAULT_EDGE_COLOR "\"];\n", from_id, to_id);
        }
    }

    DOT_("}\n");
    #undef DOT_

    fclose(dot_file);
    printf("[OK] DOT-файл сохранен: %s\n", filename);

    char cmd[512];
    snprintf(cmd, sizeof(cmd), "dot \"%s\" -Tpng -o \"%s.png\"", filename, filename);
    system(cmd);
    return OK;
}

#undef DOT_
