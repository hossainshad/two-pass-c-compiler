#ifndef AST_H
#define AST_H

#include <iostream>
#include <vector>
#include <string>
#include <fstream>
#include <map>

using namespace std;

class ASTNode {
public:
    virtual ~ASTNode() {}
    virtual string generate_code(ofstream& outcode, map<string, string>& symbol_to_temp, int& temp_count, int& label_count) const = 0;
};

// Helper function to create new temp
string new_temp(int& temp_count) {
    return "t" + to_string(temp_count++);
}

// Helper function to create new label
string new_label(int& label_count) {
    return "L" + to_string(label_count++);
}

// Expression node types

class ExprNode : public ASTNode {
protected:
    string node_type;
public:
    ExprNode(string type) : node_type(type) {}
    virtual string get_type() const { return node_type; }
};

// Variable node
class VarNode : public ExprNode {
private:
    string name;
    ExprNode* index;

public:
    VarNode(string name, string type, ExprNode* idx = nullptr)
        : ExprNode(type), name(name), index(idx) {}
    
    ~VarNode() { if(index) delete index; }
    
    bool has_index() const { return index != nullptr; }
    
    string generate_index_code(ofstream& outcode, map<string, string>& symbol_to_temp,
                              int& temp_count, int& label_count) const {
        if (!index) return "";
        
        // Generate code for index expression
        string idx_temp = index->generate_code(outcode, symbol_to_temp, temp_count, label_count);
        return idx_temp;
    }
    
    string generate_code(ofstream& outcode, map<string, string>& symbol_to_temp,
                    int& temp_count, int& label_count) const override {
        if (has_index()) {
            // Array access: a[i]
            string idx_temp = generate_index_code(outcode, symbol_to_temp, temp_count, label_count);
            string result = new_temp(temp_count);
            outcode << result << " = " << name << "[" << idx_temp << "]" << endl;
            return result;
        } else {
            // Check if variable is mapped to a temporary (e.g., function parameters)
            if (symbol_to_temp.find(name) != symbol_to_temp.end()) {
                return symbol_to_temp[name];  // Return the mapped temporary
            }
            // Simple variable - just return the name
            return name;
        }
    }
    
    string get_name() const { return name; }
};

// Constant node
class ConstNode : public ExprNode {
private:
    string value;

public:
    ConstNode(string val, string type) : ExprNode(type), value(val) {}
    
    string generate_code(ofstream& outcode, map<string, string>& symbol_to_temp,
                    int& temp_count, int& label_count) const override {
        string temp = new_temp(temp_count);
        outcode << temp << " = " << value << endl;
        return temp;
    }
};

// Binary operation node
class BinaryOpNode : public ExprNode {
private:
    string op;
    ExprNode* left;
    ExprNode* right;

public:
    BinaryOpNode(string op, ExprNode* left, ExprNode* right, string result_type)
        : ExprNode(result_type), op(op), left(left), right(right) {}
    
    ~BinaryOpNode() {
        delete left;
        delete right;
    }
    
    string generate_code(ofstream& outcode, map<string, string>& symbol_to_temp,
                        int& temp_count, int& label_count) const override {
        // Generate code for left operand
        string left_temp = left->generate_code(outcode, symbol_to_temp, temp_count, label_count);
        
        // For short-circuit evaluation of && and ||
        if (op == "&&" || op == "||") {
            string result = new_temp(temp_count);
            string label_short = new_label(label_count);
            string label_end = new_label(label_count);
            
            if (op == "&&") {
                // if left is false, skip right evaluation
                outcode << "if " << left_temp << " == 0 goto " << label_short << endl;
                string right_temp = right->generate_code(outcode, symbol_to_temp, temp_count, label_count);
                outcode << result << " = " << right_temp << endl;
                outcode << "goto " << label_end << endl;
                outcode << label_short << ":" << endl;
                outcode << result << " = 0" << endl;
                outcode << label_end << ":" << endl;
            } else { // ||
                // if left is true, skip right evaluation
                outcode << "if " << left_temp << " != 0 goto " << label_short << endl;
                string right_temp = right->generate_code(outcode, symbol_to_temp, temp_count, label_count);
                outcode << result << " = " << right_temp << endl;
                outcode << "goto " << label_end << endl;
                outcode << label_short << ":" << endl;
                outcode << result << " = 1" << endl;
                outcode << label_end << ":" << endl;
            }
            return result;
        }
        
        // Generate code for right operand
        string right_temp = right->generate_code(outcode, symbol_to_temp, temp_count, label_count);
        
        // Create result temp
        string result = new_temp(temp_count);
        outcode << result << " = " << left_temp << " " << op << " " << right_temp << endl;
        
        return result;
    }
};

// Unary operation node
class UnaryOpNode : public ExprNode {
private:
    string op;
    ExprNode* expr;

public:
    UnaryOpNode(string op, ExprNode* expr, string result_type)
        : ExprNode(result_type), op(op), expr(expr) {}
    
    ~UnaryOpNode() { delete expr; }
    
    string generate_code(ofstream& outcode, map<string, string>& symbol_to_temp,
                        int& temp_count, int& label_count) const override {
        string expr_temp = expr->generate_code(outcode, symbol_to_temp, temp_count, label_count);
        string result = new_temp(temp_count);
        
        if (op == "!") {
            outcode << result << " = " << op << " " << expr_temp << endl;
        } else {
            // Unary + or -
            outcode << result << " = " << op << " " << expr_temp << endl;
        }
        
        return result;
    }
};

// Assignment node
class AssignNode : public ExprNode {
private:
    VarNode* lhs;
    ExprNode* rhs;

public:
    AssignNode(VarNode* lhs, ExprNode* rhs, string result_type)
        : ExprNode(result_type), lhs(lhs), rhs(rhs) {}
    
    ~AssignNode() {
        delete lhs;
        delete rhs;
    }
    
    string generate_code(ofstream& outcode, map<string, string>& symbol_to_temp,
                        int& temp_count, int& label_count) const override {
        // Generate code for RHS
        string rhs_temp = rhs->generate_code(outcode, symbol_to_temp, temp_count, label_count);
        
        // Check if LHS is array access
        if (lhs->has_index()) {
            string idx_temp = lhs->generate_index_code(outcode, symbol_to_temp, temp_count, label_count);
            outcode << lhs->get_name() << "[" << idx_temp << "] = " << rhs_temp << endl;
        } else {
            outcode << lhs->get_name() << " = " << rhs_temp << endl;
        }
        
        return rhs_temp;
    }
};

// Statement node types

class StmtNode : public ASTNode {
public:
    virtual string generate_code(ofstream& outcode, map<string, string>& symbol_to_temp,
                                int& temp_count, int& label_count) const = 0;
};

// Expression statement node
class ExprStmtNode : public StmtNode {
private:
    ExprNode* expr;

public:
    ExprStmtNode(ExprNode* e) : expr(e) {}
    ~ExprStmtNode() { if(expr) delete expr; }
    
    string generate_code(ofstream& outcode, map<string, string>& symbol_to_temp,
                        int& temp_count, int& label_count) const override {
        if (expr) {
            expr->generate_code(outcode, symbol_to_temp, temp_count, label_count);
        }
        return "";
    }
};

// Block node
class BlockNode : public StmtNode {
private:
    vector<StmtNode*> statements;

public:
    ~BlockNode() {
        for (auto stmt : statements) {
            delete stmt;
        }
    }
    
    void add_statement(StmtNode* stmt) {
        if (stmt) statements.push_back(stmt);
    }
    
    string generate_code(ofstream& outcode, map<string, string>& symbol_to_temp,
                        int& temp_count, int& label_count) const override {
        for (auto stmt : statements) {
            stmt->generate_code(outcode, symbol_to_temp, temp_count, label_count);
        }
        return "";
    }
};

// If statement node
class IfNode : public StmtNode {
private:
    ExprNode* condition;
    StmtNode* then_block;
    StmtNode* else_block;

public:
    IfNode(ExprNode* cond, StmtNode* then_stmt, StmtNode* else_stmt = nullptr)
        : condition(cond), then_block(then_stmt), else_block(else_stmt) {}
    
    ~IfNode() {
        delete condition;
        delete then_block;
        if (else_block) delete else_block;
    }
    
    string generate_code(ofstream& outcode, map<string, string>& symbol_to_temp,
                    int& temp_count, int& label_count) const override {
        // Generate condition code
        string cond_temp = condition->generate_code(outcode, symbol_to_temp, temp_count, label_count);
        
        string label_then = new_label(label_count);
        string label_else = new_label(label_count);
        
        if (else_block) {
            // if-else
            outcode << "if " << cond_temp << " goto " << label_then << endl;
            outcode << "goto " << label_else << endl;
            outcode << label_then << ":" << endl;
            then_block->generate_code(outcode, symbol_to_temp, temp_count, label_count);
            string label_end = new_label(label_count);
            outcode << "goto " << label_end << endl;
            outcode << label_else << ":" << endl;
            else_block->generate_code(outcode, symbol_to_temp, temp_count, label_count);
            outcode << label_end << ":" << endl;
        } else {
            // if only
            outcode << "if " << cond_temp << " goto " << label_then << endl;
            outcode << "goto " << label_else << endl;
            outcode << label_then << ":" << endl;
            then_block->generate_code(outcode, symbol_to_temp, temp_count, label_count);
            outcode << "goto " << label_else << endl;  // ADD THIS LINE
            outcode << label_else << ":" << endl;
        }
        
        return "";
    }
};

// While statement node
class WhileNode : public StmtNode {
private:
    ExprNode* condition;
    StmtNode* body;

public:
    WhileNode(ExprNode* cond, StmtNode* body_stmt)
        : condition(cond), body(body_stmt) {}
    
    ~WhileNode() {
        delete condition;
        delete body;
    }
    
    string generate_code(ofstream& outcode, map<string, string>& symbol_to_temp,
                    int& temp_count, int& label_count) const override {
        string label_start = new_label(label_count);
        string label_body = new_label(label_count);
        string label_end = new_label(label_count);
        
        outcode << label_start << ":" << endl;
        string cond_temp = condition->generate_code(outcode, symbol_to_temp, temp_count, label_count);
        outcode << "if " << cond_temp << " goto " << label_body << endl;
        outcode << "goto " << label_end << endl;
        outcode << label_body << ":" << endl;
        body->generate_code(outcode, symbol_to_temp, temp_count, label_count);
        outcode << "goto " << label_start << endl;
        outcode << label_end << ":" << endl;
        
        return "";
    }
};

// For statement node
class ForNode : public StmtNode {
private:
    ExprNode* init;
    ExprNode* condition;
    ExprNode* update;
    StmtNode* body;

public:
    ForNode(ExprNode* init_expr, ExprNode* cond_expr, ExprNode* update_expr, StmtNode* body_stmt)
        : init(init_expr), condition(cond_expr), update(update_expr), body(body_stmt) {}
    
    ~ForNode() {
        if (init) delete init;
        if (condition) delete condition;
        if (update) delete update;
        delete body;
    }
    
    string generate_code(ofstream& outcode, map<string, string>& symbol_to_temp,
                    int& temp_count, int& label_count) const override {
        // Init
        if (init) {
            init->generate_code(outcode, symbol_to_temp, temp_count, label_count);
        }
        
        string label_start = new_label(label_count);
        string label_body = new_label(label_count);
        string label_end = new_label(label_count);
        
        // Condition check
        outcode << label_start << ":" << endl;
        if (condition) {
            string cond_temp = condition->generate_code(outcode, symbol_to_temp, temp_count, label_count);
            outcode << "if " << cond_temp << " goto " << label_body << endl;  // ← cond_temp must be here
            outcode << "goto " << label_end << endl;
            outcode << label_body << ":" << endl;
        }
        
        // Body
        body->generate_code(outcode, symbol_to_temp, temp_count, label_count);
        
        // Update
        if (update) {
            update->generate_code(outcode, symbol_to_temp, temp_count, label_count);
        }
        
        outcode << "goto " << label_start << endl;
        outcode << label_end << ":" << endl;
        
        return "";
    }
};

// Return statement node
class ReturnNode : public StmtNode {
private:
    ExprNode* expr;

public:
    ReturnNode(ExprNode* e) : expr(e) {}
    ~ReturnNode() { if (expr) delete expr; }
    
    string generate_code(ofstream& outcode, map<string, string>& symbol_to_temp,
                        int& temp_count, int& label_count) const override {
        if (expr) {
            string ret_temp = expr->generate_code(outcode, symbol_to_temp, temp_count, label_count);
            outcode << "return " << ret_temp << endl;
        } else {
            outcode << "return" << endl;
        }
        return "";
    }
};

// Declaration node
class DeclNode : public StmtNode {
private:
    string type;
    vector<pair<string, int>> vars;

public:
    DeclNode(string t) : type(t) {}
    
    void add_var(string name, int array_size = 0) {
        vars.push_back(make_pair(name, array_size));
    }
    
    string generate_code(ofstream& outcode, map<string, string>& symbol_to_temp,
                        int& temp_count, int& label_count) const override {
        // Variable declarations - just generate comments
        for (auto& var : vars) {
            if (var.second > 0) {
                outcode << "// Declaration " << type << " " << var.first << "[" << var.second << "]" << endl;
            } else {
                outcode << "// Declaration " << type << " " << var.first << endl;
            }
        }
        return "";
    }
    
    string get_type() const { return type; }
    const vector<pair<string, int>>& get_vars() const { return vars; }
};

// Function declaration node
class FuncDeclNode : public ASTNode {
private:
    string return_type;
    string name;
    vector<pair<string, string>> params;
    BlockNode* body;

public:
    FuncDeclNode(string ret_type, string n) : return_type(ret_type), name(n), body(nullptr) {}
    ~FuncDeclNode() { if (body) delete body; }
    
    void add_param(string type, string name) {
        params.push_back(make_pair(type, name));
    }
    
    void set_body(BlockNode* b) {
        body = b;
    }
    
    string generate_code(ofstream& outcode, map<string, string>& symbol_to_temp,
                    int& temp_count, int& label_count) const override {
        outcode << "// Function: " << return_type << " " << name << "(";
        for (size_t i = 0; i < params.size(); i++) {
            if (i > 0) outcode << ", ";
            outcode << params[i].first << " " << params[i].second;
        }
        outcode << ")" << endl;
        map<string, string> saved_mapping = symbol_to_temp;
        
        for (auto& param : params) {
            string temp = new_temp(temp_count);
            outcode << temp << " = " << param.second << endl;
            symbol_to_temp[param.second] = temp;  // MAP THE PARAMETER TO ITS TEMPORARY
        }
        
        // Generate body
        if (body) {
            body->generate_code(outcode, symbol_to_temp, temp_count, label_count);
        }
        symbol_to_temp = saved_mapping;
        outcode << endl;
        
        return "";
    }
};

// Helper class for function arguments
class ArgumentsNode : public ASTNode {
private:
    vector<ExprNode*> args;

public:
    ~ArgumentsNode() {
        // Don't delete args here - they'll be transferred to FuncCallNode
    }
    
    void add_argument(ExprNode* arg) {
        if (arg) args.push_back(arg);
    }
    
    ExprNode* get_argument(int index) const {
        if (index >= 0 && index < args.size()) {
            return args[index];
        }
        return nullptr;
    }
    
    size_t size() const {
        return args.size();
    }
    
    const vector<ExprNode*>& get_arguments() const {
        return args;
    }
    
    string generate_code(ofstream& outcode, map<string, string>& symbol_to_temp,
                        int& temp_count, int& label_count) const override {
        return "";
    }
};

// Function call node
class FuncCallNode : public ExprNode {
private:
    string func_name;
    vector<ExprNode*> arguments;

public:
    FuncCallNode(string name, string result_type)
        : ExprNode(result_type), func_name(name) {}
    
    ~FuncCallNode() {
        for (auto arg : arguments) {
            delete arg;
        }
    }
    
    void add_argument(ExprNode* arg) {
        if (arg) arguments.push_back(arg);
    }
    
    string generate_code(ofstream& outcode, map<string, string>& symbol_to_temp,
                int& temp_count, int& label_count) const override {
        // Generate code for each argument and immediately output param
        for (auto arg : arguments) {
            string arg_result = arg->generate_code(outcode, symbol_to_temp, temp_count, label_count);
            // Directly use the result as param (no intermediate temporary needed)
            outcode << "param " << arg_result << endl;
        }
        
        // Call function
        string result = new_temp(temp_count);
        outcode << result << " = call " << func_name << ", " << arguments.size() << endl;
        
        return result;
    }
};

// Program node
class ProgramNode : public ASTNode {
private:
    vector<ASTNode*> units;

public:
    ~ProgramNode() {
        for (auto unit : units) {
            delete unit;
        }
    }
    
    void add_unit(ASTNode* unit) {
        if (unit) units.push_back(unit);
    }
    
    string generate_code(ofstream& outcode, map<string, string>& symbol_to_temp,
                        int& temp_count, int& label_count) const override {
        for (auto unit : units) {
            unit->generate_code(outcode, symbol_to_temp, temp_count, label_count);
        }
        return "";
    }
};

#endif // AST_H