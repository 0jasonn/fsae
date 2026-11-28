import sys
import tempfile
import unittest
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parents[1]))
from check_header_declarations import declarations, duplicate_declarations


class HeaderDeclarationsTests(unittest.TestCase):
    def test_namespaces_linkage_and_multiline_prototypes(self):
        text = '#ifndef X\n#define X\nnamespace A { extern "C" {\nint run(\n int count);\n} }\n'
        self.assertEqual(list(declarations(text)), [('A::run', 4)])

    def test_globals_and_callback_parameters(self):
        text = 'extern int first, *second[4];\nvoid run(void (*callback)(int));\nextern void (*hook)(int);'
        self.assertEqual([n for n, _ in declarations(text)], ['first', 'second', 'run', 'hook'])

    def test_methods_are_qualified_and_fields_and_bodies_are_excluded(self):
        text = '''struct Node { void run(); int member; };
typedef void (*Callback)(int);
inline void local() { int value; if (value) { value++; } }
extern struct Node *nodes;
void exported();'''
        self.assertEqual([n for n, _ in declarations(text)], ['Node::run', 'local', 'nodes', 'exported'])

    def test_partial_class_methods(self):
        text = 'namespace A { class Manager { public: int get() const; void set(int); }; }'
        self.assertEqual([n for n, _ in declarations(text)], ['A::Manager::get', 'A::Manager::set'])

    def test_comments_strings_and_preprocessor_preserve_lines(self):
        text = '#define MACRO(x) \\\n+ x\n\n/* comment\n comment */\nextern const char *url = "https://example.com/{";\nvoid next();'
        self.assertEqual(list(declarations(text)), [('url', 6), ('next', 7)])

    def test_function_returning_callback(self):
        self.assertEqual([n for n, _ in declarations('void (*get_hook(int index))(int);')], ['get_hook'])

    def test_duplicate_report_excludes_wip_and_distinct_namespaces(self):
        with tempfile.TemporaryDirectory() as temporary:
            root = Path(temporary)
            (root / 'a.h').write_text('void shared(int); namespace A { void separate(); }')
            (root / 'b.h').write_text('extern "C" void shared(long); namespace B { void separate(); }')
            (root / 'wip').mkdir()
            (root / 'wip/c.h').write_text('void separate(); void shared(int);')
            result = duplicate_declarations(root)
            self.assertEqual(list(result), ['shared'])
            self.assertEqual(set(result['shared']), {'a.h', 'b.h'})


if __name__ == '__main__':
    unittest.main()
