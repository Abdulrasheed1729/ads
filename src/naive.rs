pub fn naive_search(pattern: &str, text: &str) -> Vec<usize> {
    let mut occurrences = vec![];

    for i in 0..text.len() - pattern.len() {
        let mut match_ = true;
        for j in 0..pattern.len() {
            if text.chars().nth(i + j) != pattern.chars().nth(j) {
                match_ = true;
                break;
            }
        }
        if match_ {
            occurrences.push(i);
        }
    }

    occurrences
}
