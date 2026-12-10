#include <sourcemeta/core/http_baggage.h>
#include <sourcemeta/core/test.h>

#include <cstddef>     // std::size_t
#include <string>      // std::string
#include <string_view> // std::string_view

struct Baggage {
  std::string_view name;
  std::string_view value;
  bool expected;
};

TEST_TABLE(
    Baggage,
    {.name = "the_example_from_the_specification",
     .value = "userId=alice,serverNode=DF%2028,isProduction=false",
     .expected = true},

    // The worked example carries three members, the first with two bare
    // properties and the last with a property that has a value
    // https://www.w3.org/TR/baggage/#example
    {.name = "the_worked_example_with_properties",
     .value = "key1=value1;property1;property2, key2 = value2, key3=value3; "
              "propertyKey=propertyValue",
     .expected = true},

    // There is no alternative for an empty member, so a list must hold one,
    // where tracestate allows one: "Empty and whitespace-only list members are
    // allowed" https://www.w3.org/TR/baggage/#definition
    // https://www.w3.org/TR/trace-context/#tracestate-header-field-values
    {.name = "an_empty_field_value_is_rejected",
     .value = "",
     .expected = false},
    {.name = "an_empty_member_is_rejected",
     .value = "a=1,,b=2",
     .expected = false},
    {.name = "a_whitespace_only_member_is_rejected",
     .value = "a=1, ,b=2",
     .expected = false},
    {.name = "a_trailing_comma_is_rejected",
     .value = "a=1,",
     .expected = false},

    // A member must carry a pair, so a bare key is only allowed as a property
    // https://www.w3.org/TR/baggage/#property
    {.name = "a_member_without_a_value_is_rejected",
     .value = "novalue",
     .expected = false},
    {.name = "an_empty_member_value_is_accepted",
     .value = "a=",
     .expected = true},

    // "Leading and trailing whitespaces (OWS) are allowed and are not
    // considered to be a part of the key", and the same holds of the value, so
    // a member may be padded anywhere, where the tracestate list production
    // places no whitespace inside a member at all
    // https://www.w3.org/TR/baggage/#key
    // https://www.w3.org/TR/trace-context/#list
    {.name = "whitespace_around_the_equals_sign_is_accepted",
     .value = "userId = alice",
     .expected = true},
    {.name = "whitespace_around_a_member_is_accepted",
     .value = "  a=1 , b=2  ",
     .expected = true},

    // "Uniqueness of keys between multiple list-members in a baggage-string is
    // not guaranteed", so a repeat is well formed, where tracestate holds that
    // "Only one entry per key is allowed"
    // https://www.w3.org/TR/baggage/#baggage-string
    // https://www.w3.org/TR/trace-context/#combined-header-value
    {.name = "a_duplicate_key_is_accepted",
     .value = "a=1,a=2",
     .expected = true},

    // A key is the token this module already knows, so it admits uppercase and
    // a dot, neither of which a tracestate key may carry
    // https://www.w3.org/TR/baggage/#key
    // https://www.w3.org/TR/trace-context/#key
    {.name = "an_uppercase_key_is_accepted",
     .value = "UserId=alice",
     .expected = true},
    {.name = "a_dotted_key_is_accepted",
     .value = "com.example.user=alice",
     .expected = true},
    {.name = "a_key_that_is_not_a_token_is_rejected",
     .value = "a(b)=1",
     .expected = false},
    {.name = "a_key_containing_a_space_is_rejected",
     .value = "a b=1",
     .expected = false},
    {.name = "an_empty_key_is_rejected", .value = "=1", .expected = false},

    // A property set is semi-colon delimited and its entries are "keys and/or
    // key-value pairs", so a bare key and a pair are both well formed there
    // https://www.w3.org/TR/baggage/#property
    {.name = "a_bare_property_is_accepted",
     .value = "a=1;flag",
     .expected = true},
    {.name = "a_property_with_a_value_is_accepted",
     .value = "a=1;k=v",
     .expected = true},
    {.name = "a_property_with_an_empty_value_is_accepted",
     .value = "a=1;k=",
     .expected = true},
    {.name = "several_properties_are_accepted",
     .value = "a=1;one;two=2;three",
     .expected = true},
    {.name = "whitespace_around_a_property_is_accepted",
     .value = "a=1 ; k = v ",
     .expected = true},
    {.name = "a_property_key_that_is_not_a_token_is_rejected",
     .value = "a=1;k(x)=v",
     .expected = false},
    {.name = "a_trailing_semicolon_is_rejected",
     .value = "a=1;",
     .expected = false},
    {.name = "a_trailing_semicolon_and_whitespace_are_rejected",
     .value = "a=1; ",
     .expected = false},
    {.name = "an_empty_property_is_rejected",
     .value = "a=1;;k=v",
     .expected = false},

    // A key is a token, and a token admits a percent, so the rule that a
    // percent must introduce an encoded octet binds a value and not a key.
    // These two inputs differ only in which side of the equals sign the percent
    // falls on https://www.w3.org/TR/baggage/#key
    // https://www.w3.org/TR/baggage/#value
    {.name = "a_bare_percent_in_a_key_is_accepted",
     .value = "a%b=1",
     .expected = true},
    {.name = "a_bare_percent_in_a_value_is_rejected",
     .value = "a=b%c",
     .expected = false},

    // A property key is a token on the same terms
    {.name = "a_bare_percent_in_a_property_key_is_accepted",
     .value = "a=1;b%c",
     .expected = true},

    // The property set has no uniqueness rule of its own, so a repeated
    // property key is well formed just as a repeated member key is
    // https://www.w3.org/TR/baggage/#property
    {.name = "a_duplicate_property_key_is_accepted",
     .value = "a=1;p;p=v;p=v2",
     .expected = true},

    // Encoding is what lets a value carry a delimiter, so a value made of
    // encoded tabs, quotes, semicolons and equals signs is well formed
    // https://www.w3.org/TR/baggage/#value
    {.name = "a_value_of_encoded_delimiters_is_accepted",
     .value = "SomeKey=%09%20%22%27%3B%3Dasdf%21%40%23%24%25%5E%26%2A%28%29",
     .expected = true},

    // Whitespace is allowed around every key and value, at every level
    // https://www.w3.org/TR/baggage/#key
    {.name = "whitespace_at_every_level_is_accepted",
     .value =
         "SomeKey \t = \t SomeValue \t ; \t SomeProp \t , \t SomeKey2 \t = \t "
         "SomeValue2 \t ; \t ValueProp \t = \t PropVal",
     .expected = true},

    // A value is checked wherever it appears, so what the value predicate
    // refuses a member carrying it is refused for
    // https://www.w3.org/TR/baggage/#value
    {.name = "a_member_value_with_a_bare_percent_is_rejected",
     .value = "a=100%",
     .expected = false},
    {.name = "a_member_value_with_a_bad_escape_is_rejected",
     .value = "a=%ZZ",
     .expected = false},
    {.name = "a_member_value_with_a_newline_is_rejected",
     .value = "a=one\ntwo",
     .expected = false},
    {.name = "a_property_value_with_a_bad_escape_is_rejected",
     .value = "a=1;k=%ZZ",
     .expected = false},
    {.name = "a_member_value_may_carry_an_equals_sign",
     .value = "a=b=c",
     .expected = true},

    // The grammar allows one member and up to 179 more. The separate figure of
    // 64 members is the point past which a platform "MAY drop list-members"
    // rather than a bound on what is well formed, so a list well past it is
    // accepted https://www.w3.org/TR/baggage/#definition
    // https://www.w3.org/TR/baggage/#limits
    {.name = "one_hundred_and_eighty_members_are_accepted",
     .value =
         "k0=v,k1=v,k2=v,k3=v,k4=v,k5=v,k6=v,k7=v,k8=v,k9=v,k10=v,k11=v,"
         "k12=v,k13=v,k14=v,k15=v,k16=v,k17=v,k18=v,k19=v,k20=v,k21=v,k22=v,"
         "k23=v,k24=v,k25=v,k26=v,k27=v,k28=v,k29=v,k30=v,k31=v,k32=v,k33=v,"
         "k34=v,k35=v,k36=v,k37=v,k38=v,k39=v,k40=v,k41=v,k42=v,k43=v,k44=v,"
         "k45=v,k46=v,k47=v,k48=v,k49=v,k50=v,k51=v,k52=v,k53=v,k54=v,k55=v,"
         "k56=v,k57=v,k58=v,k59=v,k60=v,k61=v,k62=v,k63=v,k64=v,k65=v,k66=v,"
         "k67=v,k68=v,k69=v,k70=v,k71=v,k72=v,k73=v,k74=v,k75=v,k76=v,k77=v,"
         "k78=v,k79=v,k80=v,k81=v,k82=v,k83=v,k84=v,k85=v,k86=v,k87=v,k88=v,"
         "k89=v,k90=v,k91=v,k92=v,k93=v,k94=v,k95=v,k96=v,k97=v,k98=v,k99=v,"
         "k100=v,k101=v,k102=v,k103=v,k104=v,k105=v,k106=v,k107=v,k108=v,"
         "k109=v,k110=v,k111=v,k112=v,k113=v,k114=v,k115=v,k116=v,k117=v,"
         "k118=v,k119=v,k120=v,k121=v,k122=v,k123=v,k124=v,k125=v,k126=v,"
         "k127=v,k128=v,k129=v,k130=v,k131=v,k132=v,k133=v,k134=v,k135=v,"
         "k136=v,k137=v,k138=v,k139=v,k140=v,k141=v,k142=v,k143=v,k144=v,"
         "k145=v,k146=v,k147=v,k148=v,k149=v,k150=v,k151=v,k152=v,k153=v,"
         "k154=v,k155=v,k156=v,k157=v,k158=v,k159=v,k160=v,k161=v,k162=v,"
         "k163=v,k164=v,k165=v,k166=v,k167=v,k168=v,k169=v,k170=v,k171=v,"
         "k172=v,k173=v,k174=v,k175=v,k176=v,k177=v,k178=v,k179=v",
     .expected = true},
    {.name = "one_hundred_and_eighty_one_members_are_rejected",
     .value =
         "k0=v,k1=v,k2=v,k3=v,k4=v,k5=v,k6=v,k7=v,k8=v,k9=v,k10=v,k11=v,"
         "k12=v,k13=v,k14=v,k15=v,k16=v,k17=v,k18=v,k19=v,k20=v,k21=v,k22=v,"
         "k23=v,k24=v,k25=v,k26=v,k27=v,k28=v,k29=v,k30=v,k31=v,k32=v,k33=v,"
         "k34=v,k35=v,k36=v,k37=v,k38=v,k39=v,k40=v,k41=v,k42=v,k43=v,k44=v,"
         "k45=v,k46=v,k47=v,k48=v,k49=v,k50=v,k51=v,k52=v,k53=v,k54=v,k55=v,"
         "k56=v,k57=v,k58=v,k59=v,k60=v,k61=v,k62=v,k63=v,k64=v,k65=v,k66=v,"
         "k67=v,k68=v,k69=v,k70=v,k71=v,k72=v,k73=v,k74=v,k75=v,k76=v,k77=v,"
         "k78=v,k79=v,k80=v,k81=v,k82=v,k83=v,k84=v,k85=v,k86=v,k87=v,k88=v,"
         "k89=v,k90=v,k91=v,k92=v,k93=v,k94=v,k95=v,k96=v,k97=v,k98=v,k99=v,"
         "k100=v,k101=v,k102=v,k103=v,k104=v,k105=v,k106=v,k107=v,k108=v,"
         "k109=v,k110=v,k111=v,k112=v,k113=v,k114=v,k115=v,k116=v,k117=v,"
         "k118=v,k119=v,k120=v,k121=v,k122=v,k123=v,k124=v,k125=v,k126=v,"
         "k127=v,k128=v,k129=v,k130=v,k131=v,k132=v,k133=v,k134=v,k135=v,"
         "k136=v,k137=v,k138=v,k139=v,k140=v,k141=v,k142=v,k143=v,k144=v,"
         "k145=v,k146=v,k147=v,k148=v,k149=v,k150=v,k151=v,k152=v,k153=v,"
         "k154=v,k155=v,k156=v,k157=v,k158=v,k159=v,k160=v,k161=v,k162=v,"
         "k163=v,k164=v,k165=v,k166=v,k167=v,k168=v,k169=v,k170=v,k171=v,"
         "k172=v,k173=v,k174=v,k175=v,k176=v,k177=v,k178=v,k179=v,k180=v",
     .expected = false},
    {.name = "a_null_byte_in_a_value_is_rejected",
     .value = std::string_view{"a=b\0"
                               "c",
                               5},
     .expected = false}) {
  EXPECT_EQ(sourcemeta::core::http_is_baggage(test_case.value),
            test_case.expected);
}

// A value is not capped by the grammar, and neither is the whole list, so one
// well past the byte figure in the limits is still well formed
// https://www.w3.org/TR/baggage/#limits
// A field value is not capped by the grammar, so the case that says so states a
// count rather than a value anyone would write out
struct BaggageLength {
  std::string_view name;
  std::size_t length;
  bool expected;
};

TEST_TABLE(BaggageLength,
           {.name = "a_field_value_over_eight_thousand_bytes_is_accepted",
            .length = 9000,
            .expected = true}) {
  EXPECT_EQ(sourcemeta::core::http_is_baggage(
                "a=" + std::string(test_case.length, 'x')),
            test_case.expected);
}
