lw_add_test(tst_classification_rules
    SOURCES tst_classification_rules.cpp
    LIBS lw::core lw::classifier
)

lw_add_test(tst_request_throttle
    SOURCES tst_request_throttle.cpp
    LIBS lw::core lw::classifier
)

lw_add_test(tst_content_classifier
    SOURCES tst_content_classifier.cpp
    LIBS lw::core lw::classifier
)
