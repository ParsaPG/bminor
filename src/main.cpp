#include <algorithm>
#include <cctype>
#include <cstddef>
#include <fstream>
#include <iostream>
#include <iterator>
#include <memory>
#include <stdexcept>
#include <string>
#include <unordered_set>
#include <utility>
#include <vector>

using namespace std;

using namespace std;

struct Token {
	string kind, value;
	size_t start, end;
	int line, col;
};
const unordered_set<string> keywords = {
	"array",   "boolean", "char",	"else",	  "false", "for",  "function", "if",
	"integer", "print",	  "return", "string", "true",  "void", "while"};
struct Lexer {
	string s;
	size_t i = 0;
	int line = 1, col = 1;
	vector<Token> out;

	explicit Lexer(string text) : s(std::move(text)) {
	}

	char peek(size_t d = 0) const {
		return i + d < s.size() ? s[i + d] : '\0';
	}

	void step() {
		if (peek() == '\n') {
			line++;
			col = 1;
		} else {
			col++;
		}
		i++;
	}

	void add(string kind, size_t begin, int ln, int cl) {
		out.push_back({kind, s.substr(begin, i - begin), begin, i, ln, cl});
	}

	vector<Token> scan() {
		while (i < s.size()) {
			size_t b = i;
			int ln = line, cl = col;
			char c = peek();
			if (isspace(static_cast<unsigned char>(c))) {
				while (isspace(static_cast<unsigned char>(peek()))) {
					step();
				}
				add("space", b, ln, cl);
				continue;
			}
			if (c == '/' && peek(1) == '/') {
				while (peek() && peek() != '\n') {
					step();
				}
				add("comment", b, ln, cl);
				continue;
			}
			if (c == '/' && peek(1) == '*') {
				step();
				step();
				while (peek() && !(peek() == '*' && peek(1) == '/')) {
					step();
				}
				if (!peek()) {
					throw runtime_error("توضیح بسته نشده در خط " +
										to_string(ln));
				}
				step();
				step();
				add("comment", b, ln, cl);
				continue;
			}
			if (isalpha(static_cast<unsigned char>(c)) || c == '_') {
				do {
					step();
				} while (isalnum(static_cast<unsigned char>(peek())) ||
						 peek() == '_');
				if (i - b > 256) {
					throw runtime_error("طول شناسه بیش از ۲۵۶ نویسه است؛ خط " +
										to_string(ln));
				}
				string word = s.substr(b, i - b);
				add(keywords.count(word) ? "keyword" : "identifier", b, ln, cl);
				continue;
			}
			if (isdigit(static_cast<unsigned char>(c))) {
				while (isdigit(static_cast<unsigned char>(peek()))) {
					step();
				}
				add("number", b, ln, cl);
				continue;
			}
			if (c == '"' || c == '\'') {
				char quote = c;
				step();
				bool closed = false;
				while (peek()) {
					if (peek() == '\\') {
						step();
						if (peek()) {
							step();
						}
						continue;
					}
					if (peek() == quote) {
						step();
						closed = true;
						break;
					}
					if (peek() == '\n') {
						break;
					}
					step();
				}
				if (!closed) {
					throw runtime_error(
						"مقدار رشته‌ای یا نویسه‌ای "
						"بسته نشده؛ خط " +
						to_string(ln));
				}
				add(quote == '"' ? "string" : "char", b, ln, cl);
				continue;
			}
			const string twoChars = s.substr(i, 2);
			if (twoChars == "++" || twoChars == "--" || twoChars == "<=" ||
				twoChars == ">=" || twoChars == "==" || twoChars == "!=" ||
				twoChars == "&&" || twoChars == "||") {
				step();
				step();
				add("operator", b, ln, cl);
				continue;
			}
			if (string("+-*/%^=!<>:;,(){}[]").find(c) != string::npos) {
				step();
				add(string("+-*/%^=!<>").find(c) != string::npos ? "operator"
																 : "punct",
					b, ln, cl);
				continue;
			}
			throw runtime_error("نویسه نامعتبر در خط " + to_string(ln) +
								"، ستون " + to_string(cl));
		}
		out.push_back({"eof", "", s.size(), s.size(), line, col});
		return out;
	}
};

struct Node {
	string type, detail;
	size_t start = 0, end = 0;
	vector<unique_ptr<Node>> children;
};
struct Parser {
	vector<Token> t;
	size_t p = 0;
	vector<string> errors;
	vector<pair<size_t, size_t>> calls, decls;

	explicit Parser(vector<Token> all) {
		for (auto &x : all) {
			if (x.kind != "space" && x.kind != "comment") {
				t.push_back(x);
			}
		}
	}

	const Token &at(size_t d = 0) const {
		return t[min(p + d, t.size() - 1)];
	}

	bool is(string v) const {
		return at().value == v;
	}

	bool take(string v) {
		if (is(v)) {
			p++;
			return true;
		}
		return false;
	}

	void need(string v) {
		if (!take(v)) {
			throw runtime_error("انتظار می‌رود '" + v +
								"' در موقعیت " + to_string(at().line) + ":" +
								to_string(at().col));
		}
	}

	Token identifier() {
		if (at().kind != "identifier") {
			throw runtime_error("شناسه مورد انتظار است؛ خط " +
								to_string(at().line));
		}
		return t[p++];
	}

	unique_ptr<Node> node(string k, size_t b, string d = "") {
		auto n = make_unique<Node>();
		n->type = k;
		n->detail = d;
		n->start = b;
		return n;
	}

	void finish(Node &n) {
		n.end = p ? t[p - 1].end : n.start;
	}

	bool typeStart() {
		return is("array") || is("integer") || is("boolean") || is("char") ||
			   is("string") || is("void");
	}

	unique_ptr<Node> type() {
		size_t b = at().start;
		auto n = node("Type", b);
		if (take("array")) {
			need("[");
			if (at().kind == "number") {
				p++;
			}
			need("]");
			n->children.push_back(type());
		} else if (typeStart()) {
			p++;
		} else {
			throw runtime_error("نوع داده مورد انتظار است؛ خط " +
								to_string(at().line));
		}
		finish(*n);
		return n;
	}

	unique_ptr<Node> primary() {
		size_t b = at().start;
		auto n = node("Expression", b);
		if (take("(")) {
			n->children.push_back(expr());
			need(")");
		} else if (at().kind == "identifier") {
			auto id = identifier();
			n->detail = id.value;
			if (take("(")) {
				n->type = "Call";
				calls.push_back({id.start, id.end});
				if (!is(")")) {
					do {
						n->children.push_back(expr());
					} while (take(","));
				}
				need(")");
			} else if (take("[")) {
				n->type = "Index";
				n->children.push_back(expr());
				need("]");
			}
		} else if (at().kind == "number" || at().kind == "string" ||
				   at().kind == "char" || is("true") || is("false")) {
			n->type = "Literal";
			n->detail = at().value;
			p++;
		} else if (take("- ")) {
		} else if (take("!") || take("-")) {
			n->type = "Unary";
			n->children.push_back(primary());
		} else {
			throw runtime_error("عبارت مورد انتظار است؛ خط " +
								to_string(at().line));
		}
		while (take("++") || take("--")) {
			n->type = "Postfix";
		}
		finish(*n);
		return n;
	}

	int precedence(string op) {
		if (op == "=") {
			return 1;
		}
		if (op == "||") {
			return 2;
		}
		if (op == "&&") {
			return 3;
		}
		if (op == "==" || op == "!=") {
			return 4;
		}
		if (op == "<" || op == ">" || op == "<=" || op == ">=") {
			return 5;
		}
		if (op == "+" || op == "-") {
			return 6;
		}
		if (op == "*" || op == "/" || op == "%") {
			return 7;
		}
		if (op == "^") {
			return 8;
		}
		return -1;
	}

	unique_ptr<Node> expr(int minp = 1) {
		auto left = primary();
		while (true) {
			string op = at().value;
			int prec = precedence(op);
			if (prec < minp) {
				break;
			}
			p++;
			auto right = expr(prec + ((op == "=" || op == "^") ? 0 : 1));
			auto n = node("Binary", left->start, op);
			n->children.push_back(std::move(left));
			n->children.push_back(std::move(right));
			finish(*n);
			left = std::move(n);
		}
		return left;
	}

	unique_ptr<Node> declaration(bool param = false) {
		size_t b = at().start;
		auto id = identifier();
		decls.push_back({id.start, id.end});
		auto n = node("Declaration", b, id.value);
		need(":");
		if (take("function")) {
			n->type = "Function";
			n->children.push_back(type());
			need("(");
			if (!is(")")) {
				do {
					n->children.push_back(declaration(true));
				} while (take(","));
			}
			need(")");
			if (take("=")) {
				n->children.push_back(statement());
			} else {
				need(";");
			}
		} else {
			n->children.push_back(type());
			if (take("=")) {
				if (take("{")) {
					auto init = node("Initializer", at().start);
					if (!is("}")) {
						do {
							init->children.push_back(expr());
						} while (take(","));
					}
					need("}");
					finish(*init);
					n->children.push_back(std::move(init));
				} else {
					n->children.push_back(expr());
				}
			}
			if (!param) {
				need(";");
			}
		}
		finish(*n);
		return n;
	}

	unique_ptr<Node> statement() {
		size_t b = at().start;
		auto n = node("Statement", b);
		if (take("{")) {
			n->type = "Block";
			while (!is("}") && at().kind != "eof") {
				if (at().kind == "identifier" && at(1).value == ":") {
					n->children.push_back(declaration());
				} else {
					n->children.push_back(statement());
				}
			}
			need("}");
		} else if (take("if")) {
			n->type = "If";
			need("(");
			n->children.push_back(expr());
			need(")");
			n->children.push_back(statement());
			if (take("else")) {
				n->children.push_back(statement());
			}
		} else if (take("for")) {
			n->type = "For";
			need("(");
			if (!is(";")) {
				n->children.push_back(expr());
			}
			need(";");
			if (!is(";")) {
				n->children.push_back(expr());
			}
			need(";");
			if (!is(")")) {
				n->children.push_back(expr());
			}
			need(")");
			n->children.push_back(statement());
		} else if (take("return")) {
			n->type = "Return";
			if (!is(";")) {
				n->children.push_back(expr());
			}
			need(";");
		} else if (take("print")) {
			n->type = "Print";
			if (!is(";")) {
				do {
					n->children.push_back(expr());
				} while (take(","));
			}
			need(";");
		} else if (take(";")) {
			n->type = "Empty";
		} else {
			n->type = "ExpressionStatement";
			n->children.push_back(expr());
			need(";");
		}
		finish(*n);
		return n;
	}

	unique_ptr<Node> parse() {
		auto root = node("Program", 0);
		while (at().kind != "eof") {
			size_t old = p;
			try {
				root->children.push_back(declaration());
			} catch (const exception &e) {
				errors.push_back(e.what());
				while (at().kind != "eof" && !is(";") && !is("}")) {
					p++;
				}
				if (is(";") || is("}")) {
					p++;
				}
				if (p == old && at().kind != "eof") {
					p++;
				}
			}
		}
		root->end = t.back().end;
		return root;
	}
};

void dump(const Node &n, ostream &o, size_t depth = 0) {
	o << string(depth * 2, ' ') << n.type;
	if (!n.detail.empty()) {
		o << " (" << n.detail << ")";
	}
	o << " [" << n.start << "," << n.end << "]\n";
	for (auto &c : n.children) {
		dump(*c, o, depth + 1);
	}
}
string escapeHtml(string s) {
	string r;
	for (char c : s) {
		if (c == '&') {
			r += "&amp;";
		} else if (c == '<') {
			r += "&lt;";
		} else if (c == '>') {
			r += "&gt;";
		} else if (c == '"') {
			r += "&quot;";
		} else {
			r += c;
		}
	}
	return r;
}
string category(const Token &t, const Parser &p) {
	for (auto x : p.calls) {
		if (t.start == x.first && t.end == x.second) {
			return "call";
		}
	}
	for (auto x : p.decls) {
		if (t.start == x.first && t.end == x.second) {
			return "declaration";
		}
	}
	return t.kind;
}
int main(int argc, char **argv) {
	if (argc < 2) {
		cerr << "روش اجرا: bminor <input.bm> [output.html]\n";
		return 2;
	}
	try {
		ifstream f(argv[1]);
		if (!f) {
			throw runtime_error("فایل ورودی باز نشد");
		}
		string s((istreambuf_iterator<char>(f)), {});
		auto tokens = Lexer(s).scan();
		Parser parser(tokens);
		auto ast = parser.parse();
		ofstream tree(string(argv[1]) + ".ast.txt");
		dump(*ast, tree);
		string output = argc > 2 ? argv[2] : string(argv[1]) + ".html";
		ofstream html(output);
		html
			<< "<!doctype html><html><head><meta charset='utf-8'>"
			   "<title>B-Minor Highlight</title>"
			   "<style>body{background:#101827;color:#e5e7eb;padding:30px;"
			   "font-family:monospace}"
			   "pre{font-size:15px;line-height:1.6;white-space:pre-wrap}"
			   ".keyword{color:#c084fc}.identifier{color:#e5e7eb}"
			   ".declaration{color:#5eead4}.call{color:#60a5fa}"
			   ".number,.char{color:#fbbf24}.string{color:#86efac}"
			   ".comment{color:#94a3b8}.operator{color:#fda4af}.punct{color:#"
			   "d1d5db}"
			   "</style></head><body><h2>رنگ‌آمیزی نحوی زبان "
			   "B-Minor</h2><pre>";
		for (auto &t : tokens) {
			if (t.kind == "eof") {
				continue;
			}
			string cat = category(t, parser);
			html << "<span class='" << cat << "'>" << escapeHtml(t.value)
				 << "</span>";
			if (t.kind != "space") {
				string ansi = "\033[0m";
				if (cat == "keyword") {
					ansi = "\033[35m";
				} else if (cat == "call") {
					ansi = "\033[34m";
				} else if (cat == "declaration") {
					ansi = "\033[36m";
				} else if (cat == "number" || cat == "char") {
					ansi = "\033[33m";
				} else if (cat == "string") {
					ansi = "\033[32m";
				} else if (cat == "comment") {
					ansi = "\033[90m";
				}
				cout << ansi << t.value << "\033[0m";
			} else {
				cout << t.value;
			}
		}
		html << "</pre></body></html>";
		for (auto &e : parser.errors) {
			cerr << "خطای نحوی: " << e << "\n";
		}
		cerr << "AST: " << argv[1] << ".ast.txt | HTML: " << output << "\n";
		return parser.errors.empty() ? 0 : 1;
	} catch (const exception &e) {
		cerr << "خطا: " << e.what() << "\n";
		return 1;
	}
}
