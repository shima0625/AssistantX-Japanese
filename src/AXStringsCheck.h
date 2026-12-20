#import <Foundation/Foundation.h>

// Formatting arguments of a string, ordered by position: "%2$@ %1$d" -> "1d 2@".
static NSString *axFormatSignature(NSString *value) {
    NSMutableArray *found = [NSMutableArray array];
    NSUInteger length = value.length, implicit = 0;
    for (NSUInteger i = 0; i < length; ++i) {
        if ([value characterAtIndex:i] != '%') continue;
        NSUInteger number = 0, position = 0;
        NSMutableString *type = [NSMutableString string];
        for (++i; i < length; ++i) {
            unichar c = [value characterAtIndex:i];
            if (c >= '0' && c <= '9') { number = number * 10 + (c - '0'); continue; }
            if (c == '$') { position = number; number = 0; continue; }
            if (c == '.' || c == '-' || c == '+' || c == ' ' || c == '#') { number = 0; continue; }
            [type appendFormat:@"%C", c];
            if (c == 'l' || c == 'h' || c == 'q' || c == 'L' || c == 'z' || c == 't' || c == 'j') continue;
            break;
        }
        if ([type isEqualToString:@"%"]) continue;
        ++implicit;
        [found addObject:[NSString stringWithFormat:@"%03lu%@", (unsigned long)(position ?: implicit), type]];
    }
    return [[found sortedArrayUsingSelector:@selector(compare:)] componentsJoinedByString:@" "];
}

// Returns a key whose Japanese text takes different arguments from the installed
// English text, or nil. Such a text would crash when the plugin formats it.
static NSString *axIncompatibleString(NSString *bundle) {
    NSString *file = @"/%@.lproj/Localizable.strings";
    NSDictionary *english = [NSDictionary dictionaryWithContentsOfFile:
        [bundle stringByAppendingFormat:file, @"en"]];
    NSDictionary *japanese = [NSDictionary dictionaryWithContentsOfFile:
        [bundle stringByAppendingFormat:file, @"ja"]];
    if (!english.count || !japanese.count) return @"Localizable.strings";
    for (NSString *key in japanese) {
        NSString *original = [english objectForKey:key];
        if (original && ![axFormatSignature(original) isEqualToString:axFormatSignature([japanese objectForKey:key])])
            return key;
    }
    return nil;
}
