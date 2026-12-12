#include "translator.h"
#include <gtest.h>
#include <memory>
#include <iostream>


namespace {
    class InspectableTranslator: public Translator {
        public:
        explicit InspectableTranslator(const std::string& expression_text) : Translator(expression_text) {}

        size_t term_count() const {return terms.size();}
        size_t polish_notation_count() const {return polish_notation.size();}
        Term *term_at(size_t position) const {return terms[position];}
        Term *polish_notation_at(size_t position) const {return polish_notation[position];}
        void change_expression(const std::string& expression_text) {expression = expression_text;}

        void use_terms_as_polish_notation() {polish_notation = terms;}

        std::string polish_notation_to_text() const {
            std::ostringstream output_text;

            for (size_t idx = 0; idx < polish_notation.size(); ++idx) {
                if (idx != 0)
                    output_text << ' ';

                if (polish_notation[idx]->get_type() == types::number)
                    output_text << static_cast<const Number*>(polish_notation[idx])->get_value();
                else if (polish_notation[idx]->get_type() == types::operation)
                    output_text << static_cast<const Operation*>(polish_notation[idx])->get_operation();
                else
                    output_text << "BRACKET";
            }

            return output_text.str();
        }
    };
};

double evaluate(const std::string& expression_text) {
    Translator translator(expression_text);
    return translator.calculate();
}

TEST(Translator, stores_expression_without_parsing) {
    InspectableTranslator translator("2+3");
    EXPECT_EQ(0, translator.term_count());
    EXPECT_EQ(0, translator.polish_notation_count());
}

TEST(Translator, parses_expression_into_correct_terms) {
    InspectableTranslator translator("12.5+(2*3)");
    EXPECT_NO_THROW(translator.expression_to_terms());
    EXPECT_EQ(7, translator.term_count());
    EXPECT_EQ(types::number, translator.term_at(0)->get_type());
    EXPECT_EQ(12.5, static_cast<Number*>(translator.term_at(0))->get_value());
    ASSERT_EQ(types::operation, translator.term_at(1)->get_type());
    EXPECT_EQ('+', static_cast<Operation*>(translator.term_at(1))->get_operation());
    EXPECT_EQ(types::open_bracket, translator.term_at(2)->get_type());
    ASSERT_EQ(types::number, translator.term_at(3)->get_type());
    EXPECT_DOUBLE_EQ(2, static_cast<Number*>(translator.term_at(3))->get_value());
    EXPECT_EQ(types::operation, translator.term_at(4)->get_type());
    EXPECT_EQ(types::number, translator.term_at(5)->get_type());
    EXPECT_EQ(types::close_bracket, translator.term_at(6)->get_type());
}

TEST(Translator, adds_number_at_end_of_expression) {
    InspectableTranslator translator("2+123");
    translator.expression_to_terms();
    EXPECT_EQ(3, translator.term_count());
    EXPECT_EQ(types::number, translator.term_at(2)->get_type());
    EXPECT_DOUBLE_EQ(123, static_cast<Number*>(translator.term_at(2))->get_value());
}

TEST(Translator, calculate_can_be_called_immediately_after_construction) {
    Translator translator("2+3");
    EXPECT_DOUBLE_EQ(5, translator.calculate());
}

TEST(Translator, accepts_dot_and_comma_decimal_separators) {
    EXPECT_DOUBLE_EQ(1.75, evaluate("0,5+1.25"));
    EXPECT_DOUBLE_EQ(0.125, evaluate("0,125"));
}

TEST(Translator, ignores_whitespace_between_tokens) {
    EXPECT_DOUBLE_EQ(14, evaluate(" \t2 +\n3 * 4\r "));
}

TEST(Translator, whitespace_does_not_join_separate_numbers) {
    InspectableTranslator translator("12 34");
    EXPECT_NO_THROW(translator.expression_to_terms());
    EXPECT_EQ(2, translator.term_count());
    EXPECT_DOUBLE_EQ(12, static_cast<Number*>(translator.term_at(0))->get_value());
    EXPECT_DOUBLE_EQ(34, static_cast<Number*>(translator.term_at(1))->get_value());
    EXPECT_THROW(translator.syntax_check(), std::invalid_argument);
}

TEST(Translator, rejects_unknown_characters) {
    const char* cases[] = {"a+2", "2^3", "2&3", "1e3", "2;3"};
    for (size_t idx = 0; idx < sizeof(cases) / sizeof(cases[0]); ++idx) {
        SCOPED_TRACE(cases[idx]);
        Translator translator(cases[idx]);
        EXPECT_THROW(translator.expression_to_terms(), std::invalid_argument);
    }
}

TEST(Translator, rejects_numbers_with_invalid_decimal_separators) {
    const char* cases[] =
        {".5", ",5", ".", ",", "1.", "1,", "1. ", "1, ",
        "1.+2", "(1.)", "1..2", "1,,2", "1.2.3", "1,2,3", "1.2,3", "1,2.3"
    };
    for (size_t idx = 0; idx < sizeof(cases) / sizeof(cases[0]); ++idx) {
        SCOPED_TRACE(cases[idx]);
        Translator translator(cases[idx]);
        EXPECT_THROW(translator.expression_to_terms(), std::invalid_argument);
    }
}

TEST(Translator, rejects_number_that_does_not_fit_double) {
    Translator translator(std::string(400, '9'));
    EXPECT_ANY_THROW(translator.expression_to_terms());
}

TEST(Translator, parsing_error_clears_partial_result) {
    InspectableTranslator translator("12+3+a");
    EXPECT_THROW(translator.expression_to_terms(), std::invalid_argument);
    EXPECT_EQ(0, translator.term_count());
    EXPECT_EQ(0, translator.polish_notation_count());
}

TEST(Translator, two_operations_in_a_row_calls_throw) {
    Translator translator("2++3");
    ASSERT_NO_THROW(translator.expression_to_terms());
    EXPECT_THROW(translator.syntax_check(), std::invalid_argument);
}

TEST(Translator, recognizes_valid_bracket_sequences) {
    const char* cases[] = {"2+3", "()", "[]", "{}", "((2))", "{2+[3*(4-1)]}"};
    for (size_t idx = 0; idx < sizeof(cases) / sizeof(cases[0]); ++idx) {
        SCOPED_TRACE(cases[idx]);
        Translator translator(cases[idx]);
        EXPECT_EQ(0, translator.is_bracket_correct());
    }
}

TEST(Translator, rejects_mismatched_missing_and_crossing_brackets) {
    const char* cases[] = {")", "]", "}", "(", "[", "{", "(2+3]", "[2+3}", "([2)]", "{[2)}", "2+3)", "((2)", ")("};
    for (size_t idx = 0; idx < sizeof(cases) / sizeof(cases[0]); ++idx) {
        SCOPED_TRACE(cases[idx]);
        Translator translator(cases[idx]);
        EXPECT_EQ(1, translator.is_bracket_correct());
    }
}

TEST(Translator, accepts_valid_syntax) {
    const char* cases[] = {"42", "2+3", "((2+3))", "{2+[3*4]}", "(0-5)*2", "0.5/2"};
    for (size_t idx = 0; idx < sizeof(cases) / sizeof(cases[0]); ++idx) {
        SCOPED_TRACE(cases[idx]);
        Translator translator(cases[idx]);
        EXPECT_NO_THROW(translator.expression_to_terms());
        EXPECT_NO_THROW(translator.syntax_check());
    }
}

TEST(Translator, rejects_empty_expression_and_empty_brackets) {
    const char* cases[] = {"", " \t\n", "()", "[]", "{}", "( )", "2+()", "(())"};
    for (size_t idx = 0; idx < sizeof(cases) / sizeof(cases[0]); ++idx) {
        SCOPED_TRACE(cases[idx]);
        Translator translator(cases[idx]);
        EXPECT_NO_THROW(translator.expression_to_terms());
        EXPECT_THROW(translator.syntax_check(), std::invalid_argument);
    }
}

TEST(Translator, rejects_missing_operators_or_operands) {
    const char* cases[] = {
        "2 3", "2(3)", "(2)3", "(2)(3)", "2++3", "2**3", "2//3", "2+-3", "2+", "2*",
        "+2", "-2", "*2", "2*(-3)", "(2+)", "(+2)"
    };
    for (size_t idx = 0; idx < sizeof(cases) / sizeof(cases[0]); ++idx) {
        SCOPED_TRACE(cases[idx]);
        Translator translator(cases[idx]);
        EXPECT_NO_THROW(translator.expression_to_terms());
        EXPECT_THROW(translator.syntax_check(), std::invalid_argument);
    }
}

TEST(Translator, syntax_check_also_checks_original_bracket_types) {
    Translator translator("(2+3]");
    EXPECT_NO_THROW(translator.expression_to_terms());
    EXPECT_THROW(translator.syntax_check(), std::invalid_argument);
}

TEST(Translator, creates_expected_polish_notation) {
    const char* cases[] = {"2+3*4", "(2+3)*4", "16/4/2", "10-5-2", "2+3*4/2", "{2+[3*4]}", "42"};
    const char* expected_polish[] = {"2 3 4 * +", "2 3 + 4 *", "16 4 / 2 /", "10 5 - 2 -", "2 3 4 * 2 / +", "2 3 4 * +", "42"};
    for (size_t idx = 0; idx < sizeof(cases) / sizeof(cases[0]); ++idx) {
        SCOPED_TRACE(cases[idx]);
        InspectableTranslator translator(cases[idx]);
        EXPECT_NO_THROW(translator.expression_to_terms());
        EXPECT_NO_THROW(translator.to_polish_notation());
        EXPECT_EQ(expected_polish[idx], translator.polish_notation_to_text());
    }
}

TEST(Translator, postfix_contains_existing_term_pointers_without_brackets) {
    InspectableTranslator translator("(2+3)*4");
    EXPECT_NO_THROW(translator.expression_to_terms());
    EXPECT_NO_THROW(translator.to_polish_notation());
    ASSERT_EQ(5, translator.polish_notation_count());
    for (size_t idx = 0; idx < translator.polish_notation_count(); ++idx) {
        Term* term_ptr = translator.polish_notation_at(idx);
        EXPECT_NE(types::open_bracket, term_ptr->get_type());
        EXPECT_NE(types::close_bracket, term_ptr->get_type());
        bool is_found = false;
        for (size_t term_idx = 0; term_idx < translator.term_count(); ++term_idx)
            if (term_ptr == translator.term_at(term_idx))
                is_found = true;
        EXPECT_TRUE(is_found);
    }
}

TEST(Translator, conversion_runs_syntax_check) {
    Translator translator("2++3");
    EXPECT_NO_THROW(translator.expression_to_terms());
    EXPECT_THROW(translator.to_polish_notation(), std::invalid_argument);
}

TEST(Translator, repeated_conversion_does_not_append_old_polish_notation) {
    InspectableTranslator translator("2+3*4");
    EXPECT_NO_THROW(translator.expression_to_terms());
    EXPECT_NO_THROW(translator.to_polish_notation());
    EXPECT_NO_THROW(translator.to_polish_notation());
    EXPECT_EQ(5, translator.polish_notation_count());
    EXPECT_EQ("2 3 4 * +", translator.polish_notation_to_text());
    EXPECT_DOUBLE_EQ(14, translator.calculate());
}

TEST(Translator, repeated_parsing_clears_old_polish_notation) {
    InspectableTranslator translator("2+3*4");
    EXPECT_NO_THROW(translator.expression_to_terms());
    EXPECT_NO_THROW(translator.to_polish_notation());
    EXPECT_NO_THROW(translator.expression_to_terms());
    EXPECT_EQ(5, translator.term_count());
    EXPECT_EQ(0, translator.polish_notation_count());
    EXPECT_NO_THROW(translator.to_polish_notation());
    EXPECT_DOUBLE_EQ(14, translator.calculate());
}

TEST(Translator, calculates_all_four_operations) {
    EXPECT_DOUBLE_EQ(10, evaluate("8+2"));
    EXPECT_DOUBLE_EQ(6, evaluate("8-2"));
    EXPECT_DOUBLE_EQ(16, evaluate("8*2"));
    EXPECT_DOUBLE_EQ(4, evaluate("8/2"));
}

TEST(Translator, subtraction_and_division_preserve_operand_order) {
    EXPECT_DOUBLE_EQ(-6, evaluate("2-8"));
    EXPECT_DOUBLE_EQ(0.25, evaluate("2/8"));
}

TEST(Translator, respects_priority_and_left_associativity) {
    EXPECT_DOUBLE_EQ(14, evaluate("2+3*4"));
    EXPECT_DOUBLE_EQ(20, evaluate("(2+3)*4"));
    EXPECT_DOUBLE_EQ(2, evaluate("16/4/2"));
    EXPECT_DOUBLE_EQ(3, evaluate("10-5-2"));
    EXPECT_DOUBLE_EQ(4, evaluate("8/4*2"));
    EXPECT_DOUBLE_EQ(8, evaluate("2+3*4/2"));
}

TEST(Translator, supports_nested_brackets_and_negative_results) {
    EXPECT_DOUBLE_EQ(11, evaluate("{2+[3*(4-1)]}"));
    EXPECT_DOUBLE_EQ(5, evaluate("(((2+3)))"));
    EXPECT_DOUBLE_EQ(-10, evaluate("(0-5)*2"));
    EXPECT_DOUBLE_EQ(6, evaluate("8-(3-1)"));
}

TEST(Translator, calculates_single_number_zero_and_fraction) {
    EXPECT_DOUBLE_EQ(42, evaluate("42"));
    EXPECT_DOUBLE_EQ(0, evaluate("0"));
    EXPECT_DOUBLE_EQ(0.125, evaluate("1/8"));
    EXPECT_DOUBLE_EQ(0.3, evaluate("0.1+0.2"));
}

TEST(Translator, rejects_division_by_zero_including_computed_zero) {
    EXPECT_ANY_THROW(evaluate("1/0"));
    EXPECT_ANY_THROW(evaluate("1/(2-2)"));
}

TEST(Translator, allows_small_nonzero_divison_within_the_margin_of_error) {
    EXPECT_DOUBLE_EQ(1, evaluate("0.000001/0.000001"));
    EXPECT_DOUBLE_EQ(1, evaluate("0.000001/(0.000002-0.000001)"));
}

TEST(Translator, rejects_arithmetic_overflow) {
    const std::string large_number(200, '9');
    EXPECT_THROW(evaluate(large_number + "*" + large_number), std::overflow_error);
}

TEST(Translator, can_recover_after_parsing_and_arithmetic_errors) {
    // например чтобы не останавливать работу программы калькулятора, при неверно введенном выражении, а ошибку выводить текстом
    InspectableTranslator translator("2+a");
    EXPECT_THROW(translator.expression_to_terms(), std::invalid_argument);
    translator.change_expression("1/0");
    translator.expression_to_terms();
    translator.to_polish_notation();
    EXPECT_ANY_THROW(translator.calculate());
    translator.change_expression("2+3");
    translator.expression_to_terms();
    translator.to_polish_notation();
    EXPECT_DOUBLE_EQ(5, translator.calculate());
}

TEST(Translator, can_calculate_long_expression) {
    std::string long_expression = "1";
    for (int step = 0; step < 2000; ++step)
        long_expression += "+1";
    EXPECT_DOUBLE_EQ(2001, evaluate(long_expression));
}

TEST(Translator, handles_lots_of_brackets) {
    EXPECT_DOUBLE_EQ(5, evaluate(std::string(300, '(') + "2+3" + std::string(300, ')')));
}

TEST(Translator, generated_expressions_match_independent_cpp_calculations) {
    for (int first = 1; first <= 10; ++first) {
        for (int second = 1; second <= 7; ++second) {
            for (int third = 1; third <= 4; ++third) {
                const std::string first_text = std::to_string(first);
                const std::string second_text = std::to_string(second);
                const std::string third_text = std::to_string(third);
                SCOPED_TRACE(first_text + ", " + second_text + ", " + third_text);
                EXPECT_DOUBLE_EQ(first + second * third, evaluate(first_text + "+" + second_text + "*" + third_text));
                EXPECT_DOUBLE_EQ(static_cast<double>(first - second) / third, evaluate("(" + first_text + "-" + second_text + ")/" + third_text));
                EXPECT_DOUBLE_EQ(static_cast<double>(first) / second * third, evaluate(first_text + "/" + second_text + "*" + third_text));
            }
        }
    }
}

TEST(Translator, calculate_runs_all_syntax_and_bracket_checks) {
    const char* invalid_expressions[] = {
        "", " ", "()", "2++3", "2 3", "2(3)", "(2)(3)",
        "2+", "-2", "(2+3]", "([2)]", ")2(", "(2+3"
    };
    for (size_t idx = 0; idx < sizeof(invalid_expressions) / sizeof(invalid_expressions[0]); ++idx) {
        SCOPED_TRACE(invalid_expressions[idx]);
        Translator translator(invalid_expressions[idx]);
        EXPECT_THROW(translator.calculate(), std::invalid_argument);
    }
}

TEST(Translator, calculate_runs_lexical_check) {
    const char* invalid_expressions[] = {"a+2", "2^3", ".5", "1.", "1.2.3", "1,2,3"};
    for (size_t idx = 0; idx < sizeof(invalid_expressions) / sizeof(invalid_expressions[0]); ++idx) {
        SCOPED_TRACE(invalid_expressions[idx]);
        Translator translator(invalid_expressions[idx]);
        EXPECT_THROW(translator.calculate(), std::invalid_argument);
    }
}

TEST(Translator, calculate_builds_terms_and_polish_notation) {
    InspectableTranslator translator("(2+3)*4");
    EXPECT_EQ(0, translator.term_count());
    EXPECT_EQ(0, translator.polish_notation_count());
    EXPECT_DOUBLE_EQ(20, translator.calculate());
    EXPECT_EQ(7, translator.term_count());
    EXPECT_EQ(5, translator.polish_notation_count());
    EXPECT_EQ("2 3 + 4 *", translator.polish_notation_to_text());
}

TEST(Translator, calculate_uses_current_expression_on_every_call) {
    InspectableTranslator translator("2+3");
    EXPECT_DOUBLE_EQ(5, translator.calculate());
    translator.change_expression("{8-[3*2]}/2");
    EXPECT_DOUBLE_EQ(1, translator.calculate());
    EXPECT_EQ("8 3 2 * - 2 /", translator.polish_notation_to_text());
}

TEST(Translator, calculate_replaces_existing_incorrect_postfix) {
    InspectableTranslator translator("2+3");
    translator.expression_to_terms();
    translator.use_terms_as_polish_notation(); // Получилось 2 + 3.
    EXPECT_DOUBLE_EQ(5, translator.calculate());
    EXPECT_EQ("2 3 +", translator.polish_notation_to_text());
}

TEST(Translator, repeated_calculate_does_not_accumulate_terms_or_postfix) {
    InspectableTranslator translator("(2+3)*4");
    for (int iteration = 0; iteration < 100; ++iteration) {
        ASSERT_DOUBLE_EQ(20, translator.calculate());
        ASSERT_EQ(7, translator.term_count());
        ASSERT_EQ(5, translator.polish_notation_count());
    }
}

TEST(Translator, repeated_arithmetic_error_does_not_prevent_reuse) {
    InspectableTranslator translator("1/(2-2)");
    EXPECT_ANY_THROW(translator.calculate());
    EXPECT_ANY_THROW(translator.calculate());
    translator.change_expression("6/2");
    EXPECT_DOUBLE_EQ(3, translator.calculate());
}

TEST(Translator, full_calculation_can_recover_from_syntax_error) {
    InspectableTranslator translator("2++3");
    EXPECT_THROW(translator.calculate(), std::invalid_argument);
    translator.change_expression("7*(4-2)");
    EXPECT_DOUBLE_EQ(14, translator.calculate());
}